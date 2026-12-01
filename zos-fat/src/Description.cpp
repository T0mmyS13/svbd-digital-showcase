#include "Description.h"
#include "BinaryIo.h"
#include "FatConstants.h"

#include <algorithm>
#include <cstring>
#include <iterator>

using namespace FatConstants;

Description Description::create(std::int32_t diskSize)
{
    Description description;
    std::copy(std::begin(Signature), std::end(Signature), description.signature);

    // cluster data + one entry in each FAT
    const std::int32_t costPerCluster = ClusterSize + FatCopies * FatEntrySize;
    const std::int32_t clusterCount = (diskSize - DescriptionSize) / costPerCluster;
    const std::int32_t fatSize = clusterCount * FatEntrySize;

    description.disk_size = diskSize;
    description.cluster_size = ClusterSize;
    description.cluster_count = clusterCount;
    description.fat_entries_count = clusterCount;
    description.fat1_start_address = DescriptionSize;
    description.fat2_start_address = DescriptionSize + fatSize;
    description.data_start_address = DescriptionSize + FatCopies * fatSize;
    return description;
}

Description Description::read(std::istream& input)
{
    Description description;
    input.read(description.signature, sizeof(description.signature));
    description.disk_size = BinaryIo::readInt32(input);
    description.cluster_size = BinaryIo::readInt32(input);
    description.cluster_count = BinaryIo::readInt32(input);
    description.fat_entries_count = BinaryIo::readInt32(input);
    description.fat1_start_address = BinaryIo::readInt32(input);
    description.fat2_start_address = BinaryIo::readInt32(input);
    description.data_start_address = BinaryIo::readInt32(input);
    return description;
}

void Description::write(std::ostream& output) const
{
    output.write(signature, sizeof(signature));
    BinaryIo::writeInt32(output, disk_size);
    BinaryIo::writeInt32(output, cluster_size);
    BinaryIo::writeInt32(output, cluster_count);
    BinaryIo::writeInt32(output, fat_entries_count);
    BinaryIo::writeInt32(output, fat1_start_address);
    BinaryIo::writeInt32(output, fat2_start_address);
    BinaryIo::writeInt32(output, data_start_address);
}

bool Description::isValid(std::int64_t fileSize) const
{
    if (std::memcmp(signature, Signature, sizeof(Signature)) != 0)
    {
        return false;
    }
    if (cluster_size <= 0 || cluster_count <= 0 || fat_entries_count != cluster_count)
    {
        return false;
    }

    // int64 to avoid overflow
    const std::int64_t fatSize = static_cast<std::int64_t>(fat_entries_count) * FatEntrySize;
    const std::int64_t dataSize = static_cast<std::int64_t>(cluster_count) * cluster_size;

    return disk_size == fileSize && fat1_start_address == DescriptionSize &&
           fat2_start_address == DescriptionSize + fatSize &&
           data_start_address == DescriptionSize + FatCopies * fatSize && data_start_address + dataSize <= fileSize;
}
