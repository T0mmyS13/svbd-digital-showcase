#include "FatTable.h"
#include "BinaryIo.h"
#include "FatConstants.h"

std::vector<std::int32_t> FatTable::createEmpty(std::int32_t entryCount)
{
    std::vector<std::int32_t> fat(entryCount, FatConstants::FatUnused);
    fat[FatConstants::RootCluster] = FatConstants::FatFileEnd;
    return fat;
}

void FatTable::write(std::ostream& output, const std::vector<std::int32_t>& fat)
{
    for (const std::int32_t entry : fat)
    {
        BinaryIo::writeInt32(output, entry);
    }
}

std::vector<std::int32_t> FatTable::read(std::istream& input, std::int32_t entryCount)
{
    std::vector<std::int32_t> fat(entryCount);
    for (std::int32_t& entry : fat)
    {
        entry = BinaryIo::readInt32(input);
    }
    return fat;
}
