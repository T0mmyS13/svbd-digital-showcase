#include "Resolver.h"
#include "Directory.h"
#include "FatConstants.h"

#include <optional>

using namespace FatConstants;

namespace
{
// looks up one name in the directory stored in the cluster
std::optional<DirectoryItem> findItem(Image& image, std::int32_t cluster, const std::string& name)
{
    for (const DirectoryItem& item : Directory::readItems(image.readCluster(cluster)))
    {
        if (item.getName() == name)
        {
            return item;
        }
    }
    return std::nullopt;
}
}

ResolveResult Resolver::resolve(Image& image, const std::vector<std::string>& names)
{
    ResolveResult result;

    // root has no item on the disk
    if (names.empty())
    {
        result.parentFound = true;
        result.parentCluster = RootCluster;
        result.found = true;
        result.item.isDirectory = true;
        result.item.start_cluster = RootCluster;
        return result;
    }

    std::int32_t cluster = RootCluster;
    for (std::size_t i = 0; i + 1 < names.size(); ++i)
    {
        const std::optional<DirectoryItem> dir = findItem(image, cluster, names[i]);

        if (!dir || !dir->isDirectory)
        {
            return result;
        }
        cluster = dir->start_cluster;
    }

    result.parentFound = true;
    result.parentCluster = cluster;

    const std::optional<DirectoryItem> item = findItem(image, cluster, names.back());
    if (item)
    {
        result.found = true;
        result.item = *item;
    }
    return result;
}
