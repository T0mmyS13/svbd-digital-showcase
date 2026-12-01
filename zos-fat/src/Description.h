#pragma once

#include <cstdint>
#include <istream>
#include <ostream>

/// Header at the start of the image, says where each part is stored.
/// Field names are from the assignment.
struct Description
{
    char signature[9]{};                // "zos-fat", padded with zeros
    std::int32_t disk_size{};           // size of the whole image in bytes
    std::int32_t cluster_size{};        // 4096
    std::int32_t cluster_count{};       // number of data clusters
    std::int32_t fat_entries_count{};   // same as cluster_count
    std::int32_t fat1_start_address{};  // offset of FAT1, always 37
    std::int32_t fat2_start_address{};  // offset of FAT2
    std::int32_t data_start_address{};  // offset of cluster 0

    /// Computes the layout for a disk of the given size in bytes.
    static Description create(std::int32_t diskSize);
    /// Reads the header in the same order as write.
    static Description read(std::istream& input);

    /// Writes the header field by field, 37 bytes without padding.
    void write(std::ostream& output) const;
    /// Checks the signature and layout.
    bool isValid(std::int64_t fileSize) const;
};
