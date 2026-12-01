#include "Image.h"
#include "BinaryIo.h"
#include "FatConstants.h"
#include "FatTable.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

using namespace FatConstants;

void Image::createFile(const std::string& path, std::int32_t diskSize)
{
    const Description description = Description::create(diskSize);
    const std::vector<std::int32_t> fat = FatTable::createEmpty(description.fat_entries_count);

    std::ofstream output(path, std::ios::binary | std::ios::trunc);

    if (!output.is_open())
    {
        throw std::runtime_error("Could not create image file.");
    }

    description.write(output);
    FatTable::write(output, fat);
    FatTable::write(output, fat);

    // extend the file to its full size
    output.seekp(diskSize - 1);
    output.put('\0');
    output.close();

    if (output.fail())
    {
        throw std::runtime_error("Failed to write image file.");
    }
}

void Image::load(const std::string& path)
{
    close();

    m_file.open(path, std::ios::in | std::ios::out | std::ios::binary);

    if (!m_file.is_open())
    {
        close();
        throw std::runtime_error("Could not open image file.");
    }

    m_file.seekg(0, std::ios::end);
    const std::int64_t fileSize = m_file.tellg();
    m_file.seekg(0);

    const Description description = Description::read(m_file);

    if (!m_file || !description.isValid(fileSize))
    {
        close();
        throw std::runtime_error("File does not contain a valid filesystem.");
    }

    m_file.seekg(description.fat1_start_address);
    std::vector<std::int32_t> fat = FatTable::read(m_file, description.fat_entries_count);

    if (!m_file)
    {
        close();
        throw std::runtime_error("Failed to read the FAT.");
    }

    m_description = description;
    m_fat = std::move(fat);
}

void Image::checkCluster(std::int32_t cluster) const
{
    if (cluster < 0 || cluster >= m_description.cluster_count)
    {
        throw std::out_of_range("Cluster number is out of range.");
    }
}

std::vector<char> Image::readCluster(std::int32_t cluster)
{
    checkCluster(cluster);

    // int64 to avoid overflow
    const std::int64_t address = m_description.data_start_address
        + static_cast<std::int64_t>(cluster) * ClusterSize;

    std::vector<char> data(ClusterSize);
    m_file.seekg(address);
    m_file.read(data.data(), ClusterSize);

    if (!m_file)
    {
        // reset the stream after an error
        m_file.clear();
        throw std::runtime_error("Failed to read a cluster.");
    }
    return data;
}

void Image::writeCluster(std::int32_t cluster, const std::vector<char>& data)
{
    checkCluster(cluster);

    if (data.size() != ClusterSize)
    {
        throw std::invalid_argument("Cluster data must have exactly one cluster size.");
    }

    const std::int64_t address = m_description.data_start_address
        + static_cast<std::int64_t>(cluster) * ClusterSize;

    m_file.seekp(address);
    m_file.write(data.data(), ClusterSize);
    // write to the file immediately
    m_file.flush();

    if (!m_file)
    {
        m_file.clear();
        throw std::runtime_error("Failed to write a cluster.");
    }
}

std::vector<std::int32_t> Image::getChain(std::int32_t start) const
{
    checkCluster(start);

    std::vector<std::int32_t> chain;
    std::vector<bool> visited(m_fat.size(), false);
    std::int32_t cluster = start;

    while (true)
    {
        if (visited[cluster])
        {
            throw std::runtime_error("Cluster chain contains a cycle.");
        }
        visited[cluster] = true;
        chain.push_back(cluster);

        const std::int32_t next = m_fat[cluster];

        if (next == FatFileEnd)
        {
            return chain;
        }
        // also covers FAT_UNUSED and FAT_BAD_CLUSTER
        if (next < 0 || next >= m_description.cluster_count)
        {
            throw std::runtime_error("Cluster chain contains an invalid link.");
        }
        cluster = next;
    }
}

std::vector<std::int32_t> Image::allocateChain(std::int32_t count, bool consecutive)
{
    if (count < 1)
    {
        throw std::invalid_argument("A chain needs at least one cluster.");
    }

    // find free clusters
    std::vector<std::int32_t> chain;
    for (std::int32_t cluster = 0; cluster < m_description.cluster_count && chain.size() < static_cast<std::size_t>(count);
         ++cluster)
    {
        if (m_fat[cluster] == FatUnused)
        {
            chain.push_back(cluster);
        }
        else if (consecutive)
        {
            // not consecutive, start again
            chain.clear();
        }
    }

    if (chain.size() < static_cast<std::size_t>(count))
    {
        throw std::runtime_error("Not enough free clusters.");
    }

    for (std::size_t i = 0; i + 1 < chain.size(); ++i)
    {
        m_fat[chain[i]] = chain[i + 1];
    }
    m_fat[chain.back()] = FatFileEnd;

    saveFatEntries(chain);
    return chain;
}

void Image::freeChain(std::int32_t start)
{
    // check the chain before any change
    const std::vector<std::int32_t> chain = getChain(start);

    for (const std::int32_t cluster : chain)
    {
        m_fat[cluster] = FatUnused;
    }
    saveFatEntries(chain);
}

void Image::saveFatEntries(const std::vector<std::int32_t>& clusters)
{
    for (const std::int32_t start : {m_description.fat1_start_address, m_description.fat2_start_address})
    {
        for (const std::int32_t cluster : clusters)
        {
            m_file.seekp(start + static_cast<std::int64_t>(cluster) * FatEntrySize);
            BinaryIo::writeInt32(m_file, m_fat[cluster]);
        }
    }
    m_file.flush();

    if (!m_file)
    {
        m_file.clear();
        throw std::runtime_error("Failed to write the FAT.");
    }
}

bool Image::isLoaded() const
{
    return m_file.is_open();
}

void Image::close()
{
    if (m_file.is_open())
    {
        m_file.close();
    }
    m_file.clear();
    m_fat.clear();
    m_description = Description{};
}

std::vector<char> Image::readData(std::int32_t start, std::int32_t size)
{
    std::vector<char> data;
    for (std::int32_t cluster : getChain(start))
    {
        const std::vector<char> part = readCluster(cluster);
        data.insert(data.end(), part.begin(), part.end());
    }

    if (static_cast<std::size_t>(size) > data.size())
    {
        throw std::runtime_error("File is shorter than its size.");
    }
    data.resize(size);
    return data;
}

std::int32_t Image::writeData(const std::vector<char>& data, bool consecutive)
{
    // empty file has one cluster too
    const std::size_t clusters = std::max<std::size_t>(1, (data.size() + ClusterSize - 1) / ClusterSize);
    const std::vector<std::int32_t> chain = allocateChain(static_cast<std::int32_t>(clusters), consecutive);

    for (std::size_t i = 0; i < chain.size(); ++i)
    {
        std::vector<char> part(ClusterSize, 0);
        const std::size_t begin = i * ClusterSize;
        const std::size_t end = std::min(data.size(), begin + ClusterSize);
        std::copy(data.begin() + begin, data.begin() + end, part.begin());
        writeCluster(chain[i], part);
    }
    return chain[0];
}
