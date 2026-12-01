#include "BinaryIo.h"

void BinaryIo::writeInt32(std::ostream& output, std::int32_t value)
{
    output.write(reinterpret_cast<const char*>(&value), sizeof(value));
}

std::int32_t BinaryIo::readInt32(std::istream& input)
{
    std::int32_t value = 0;
    input.read(reinterpret_cast<char*>(&value), sizeof(value));
    return value;
}
