#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <vector>

/// Creates, writes and reads the FAT. Entry i belongs to cluster i.
class FatTable
{
public:
    /// FAT of an empty disk: only root (cluster 0) is used.
    static std::vector<std::int32_t> createEmpty(std::int32_t entryCount);
    /// Writes all entries at the current position.
    static void write(std::ostream& output, const std::vector<std::int32_t>& fat);
    /// Reads entryCount entries from the current position.
    static std::vector<std::int32_t> read(std::istream& input, std::int32_t entryCount);
};
