#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "DirectoryItem.h"
#include "Image.h"

/// What a command needs to know about a path.
struct ResolveResult
{
    bool parentFound = false;       // all names but the last are existing directories
    std::int32_t parentCluster = 0; // cluster of the parent directory
    bool found = false;             // the last name exists in the parent
    DirectoryItem item;             // the found item, valid only when found
};

/// Finds a path on the disk, directory by directory from root.
class Resolver
{
public:
    /// Names come from Path::split, empty names mean root.
    static ResolveResult resolve(Image& image, const std::vector<std::string>& names);
};
