#include "Directory.h"
#include "FatConstants.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace FatConstants;

std::vector<DirectoryItem> Directory::readItems(const std::vector<char>& cluster)
{
    if (cluster.size() != ClusterSize)
    {
        throw std::invalid_argument("Directory data must have exactly one cluster size.");
    }

    std::istringstream input(std::string(cluster.begin(), cluster.end()));
    std::vector<DirectoryItem> items;

    for (std::int32_t i = 0; i < ItemsPerCluster; ++i)
    {
        const DirectoryItem item = DirectoryItem::read(input);

        // empty name means a free slot
        if (item.item_name[0] != '\0')
        {
            items.push_back(item);
        }
    }
    return items;
}

std::vector<char> Directory::writeItems(const std::vector<DirectoryItem>& items)
{
    if (items.size() > static_cast<std::size_t>(ItemsPerCluster))
    {
        throw std::runtime_error("Directory is full.");
    }

    std::ostringstream output;
    for (const DirectoryItem& item : items)
    {
        item.write(output);
    }

    const std::string bytes = output.str();
    std::vector<char> cluster(ClusterSize, '\0');
    std::copy(bytes.begin(), bytes.end(), cluster.begin());
    return cluster;
}
