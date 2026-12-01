#pragma once

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "Description.h"

/// An opened filesystem: the host file plus its header and FAT in memory.
class Image
{
private:
    std::fstream m_file;              // the image file, open while loaded
    Description m_description;        // header read from the file
    std::vector<std::int32_t> m_fat;  // FAT loaded in memory

    /// Throws std::out_of_range for a cluster outside the disk.
    void checkCluster(std::int32_t cluster) const;
    /// Writes the given FAT entries to both FAT copies in the file.
    void saveFatEntries(const std::vector<std::int32_t>& clusters);

public:
    /// Creates or overwrites the file with an empty filesystem of the given size.
    static void createFile(const std::string& path, std::int32_t diskSize);

    /// Opens the file and reads its header and FAT.
    void load(const std::string& path);
    /// Closes the image.
    void close();

    /// Reads one whole cluster of the data area.
    /// Throws std::out_of_range for a cluster outside the disk.
    std::vector<char> readCluster(std::int32_t cluster);
    /// Writes one whole cluster; data must have exactly ClusterSize bytes.
    void writeCluster(std::int32_t cluster, const std::vector<char>& data);

    /// Clusters of the chain from start. Throws std::runtime_error for a broken chain.
    std::vector<std::int32_t> getChain(std::int32_t start) const;
    /// Allocates a chain of count clusters, optionally consecutive.
    /// Throws std::runtime_error when there is not enough space.
    std::vector<std::int32_t> allocateChain(std::int32_t count, bool consecutive = false);
    /// Frees all clusters of the chain.
    void freeChain(std::int32_t start);
    /// Reads size bytes from the chain.
    std::vector<char> readData(std::int32_t start, std::int32_t size);
    /// Stores data into a new chain and returns its first cluster.
    std::int32_t writeData(const std::vector<char>& data, bool consecutive = false);

    /// True when a valid image is open.
    bool isLoaded() const;
};
