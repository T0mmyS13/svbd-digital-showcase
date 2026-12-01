#pragma once

#include <cstdint>
#include <string>

/// Parses the size argument of format.
class DiskSizeParser
{
public:
    /// Converts "600MB" (any case of MB) to bytes. Throws std::invalid_argument for bad input.
    static std::int32_t parse(const std::string& text);
};
