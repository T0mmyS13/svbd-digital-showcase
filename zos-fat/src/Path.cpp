#include "Path.h"

#include <sstream>

std::vector<std::string> Path::split(const std::string& path, const std::vector<std::string>& currentPath)
{
    std::vector<std::string> names;
    if (path.empty() || path[0] != '/')
    {
        names = currentPath;
    }

    std::istringstream input(path);
    for (std::string part; std::getline(input, part, '/');)
    {
        if (part.empty() || part == ".")
        {
            continue;
        }
        if (part == "..")
        {
            // ".." in root stays in root
            if (!names.empty())
            {
                names.pop_back();
            }
            continue;
        }
        names.push_back(part);
    }
    return names;
}
