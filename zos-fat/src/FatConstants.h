#pragma once

#include <cstdint>

namespace FatConstants
{
// values stored in the FAT instead of the next cluster (names from the assignment)
inline constexpr std::int32_t FatUnused = INT32_MAX - 1;     // FAT_UNUSED, free cluster
inline constexpr std::int32_t FatFileEnd = INT32_MAX - 2;    // FAT_FILE_END, last cluster of a chain
inline constexpr std::int32_t FatBadCluster = INT32_MAX - 3; // FAT_BAD_CLUSTER, never used

inline constexpr std::int32_t ClusterSize = 4096; // bytes in one cluster
inline constexpr std::int32_t FatEntrySize = 4;   // one FAT entry is an int32
inline constexpr std::int32_t FatCopies = 2;      // FAT1 and FAT2
inline constexpr std::int32_t RootCluster = 0;    // root directory

inline constexpr char Signature[9] = "zos-fat"; // identifies the image

// 9 signature bytes + 7 int32 fields; sizeof(Description) is bigger because of padding
inline constexpr std::int32_t DescriptionSize = 37;

inline constexpr std::int32_t ItemNameSize = 12;   // 8 + 3 characters + '\0'
inline constexpr std::int32_t NameLength = 8;      // max length of the name
inline constexpr std::int32_t ExtensionLength = 3; // max length of the extension
// 12 name bytes + 1 flag byte + 2 int32 fields
inline constexpr std::int32_t DirectoryItemSize = 21;
// a directory has one cluster: 4096 / 21 = 195 items
inline constexpr std::int32_t ItemsPerCluster = ClusterSize / DirectoryItemSize;
}
