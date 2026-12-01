#pragma once

#include <cstdint>
#include <istream>
#include <ostream>

/// Reads and writes int32 values as 4 bytes.
class BinaryIo
{
public:
    /// Writes the 4 bytes of the value as they are in memory.
    static void writeInt32(std::ostream& output, std::int32_t value);
    /// Reads a 4-byte value.
    static std::int32_t readInt32(std::istream& input);
};
