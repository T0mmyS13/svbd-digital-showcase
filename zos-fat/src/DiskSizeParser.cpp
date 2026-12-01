#include "DiskSizeParser.h"

#include <cctype>
#include <sstream>
#include <stdexcept>

// the size in bytes must fit into the int32 disk_size field, 2048 MB is already 2^31
constexpr std::int64_t MaxDiskMegabytes = 2047;
constexpr std::int64_t BytesPerMegabyte = 1024 * 1024;

std::int32_t DiskSizeParser::parse(const std::string& text)
{
    std::istringstream stream(text);
    std::int64_t megabytes = 0;
    std::string unit;

    if (!(stream >> megabytes >> unit))
    {
        throw std::invalid_argument("Invalid disk size. Expected a size like 600MB.");
    }

    for (char& c : unit)
    {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    if (unit != "MB")
    {
        throw std::invalid_argument("Invalid disk size. Expected a size like 600MB.");
    }

    if (megabytes <= 0 || megabytes > MaxDiskMegabytes)
    {
        throw std::invalid_argument("Disk size must be between 1 and " + std::to_string(MaxDiskMegabytes) + " MB.");
    }

    return static_cast<std::int32_t>(megabytes * BytesPerMegabyte);
}
