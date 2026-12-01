#pragma once

#include <string>
#include <vector>

/// Parses paths.
class Path
{
public:
    /// Splits the path to names from root and handles ".", ".." and "//".
    /// A relative path starts from currentPath.
    static std::vector<std::string> split(const std::string& path, const std::vector<std::string>& currentPath);
};
