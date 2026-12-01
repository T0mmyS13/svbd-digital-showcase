#pragma once

#include <vector>

#include "DirectoryItem.h"

/// Converts a directory cluster to a list of items and back.
class Directory
{
public:
    /// Returns the used items of the cluster, free slots are skipped.
    static std::vector<DirectoryItem> readItems(const std::vector<char>& cluster);
    /// Packs the items into one cluster, the rest is zeros.
    /// Throws std::runtime_error when there are more than 195 items.
    static std::vector<char> writeItems(const std::vector<DirectoryItem>& items);
};
