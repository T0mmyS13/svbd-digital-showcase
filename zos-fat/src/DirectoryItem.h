#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

#include "FatConstants.h"

/// One item of a directory: a file or a subdirectory (21 bytes on the disk).
/// Field names are from the assignment.
struct DirectoryItem
{
    char item_name[FatConstants::ItemNameSize]{}; // 8.3 name without the dot, first byte 0 = free slot
    bool isDirectory{};                            // true for a directory
    std::int32_t size{};                           // file size in bytes, 0 for a directory
    std::int32_t start_cluster{};                  // first cluster of the data

    /// Stores the name as 8.3: name in bytes 0-7, extension in bytes 8-10.
    /// Throws std::invalid_argument when the name does not fit.
    void setName(const std::string& name);
    /// Returns the name with the dot, e.g. "readme.txt".
    std::string getName() const;

    /// Reads one item.
    static DirectoryItem read(std::istream& input);
    /// Writes the item field by field, 21 bytes.
    void write(std::ostream& output) const;
};
