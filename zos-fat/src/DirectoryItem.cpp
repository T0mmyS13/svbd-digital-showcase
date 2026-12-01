#include "DirectoryItem.h"
#include "BinaryIo.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

using namespace FatConstants;

void DirectoryItem::setName(const std::string& name)
{
    const std::size_t dot = name.find('.');
    const std::string base = name.substr(0, dot);

    std::string extension = "";
    if (dot != std::string::npos)
    {
        extension = name.substr(dot + 1);
    }

    if (base.empty() || base.size() > NameLength)
    {
        throw std::invalid_argument("Name must have 1 to 8 characters.");
    }
    if (extension.size() > ExtensionLength)
    {
        throw std::invalid_argument("Extension must have at most 3 characters.");
    }
    // names like "a." are not allowed
    if (dot != std::string::npos && extension.empty())
    {
        throw std::invalid_argument("Extension cannot be empty.");
    }
    if (extension.find('.') != std::string::npos)
    {
        throw std::invalid_argument("Name can contain only one dot.");
    }

    std::fill(std::begin(item_name), std::end(item_name), '\0');
    std::copy(base.begin(), base.end(), item_name);
    std::copy(extension.begin(), extension.end(), item_name + NameLength);
}

std::string DirectoryItem::getName() const
{
    std::string name = "";
    for (int i = 0; i < NameLength; i++)
    {
        if (item_name[i] == '\0')
        {
            break;
        }
        name += item_name[i];
    }

    std::string extension = "";
    for (int i = NameLength; i < NameLength + ExtensionLength; i++)
    {
        if (item_name[i] == '\0')
        {
            break;
        }
        extension += item_name[i];
    }

    if (!extension.empty())
    {
        name += "." + extension;
    }
    return name;
}

DirectoryItem DirectoryItem::read(std::istream& input)
{
    DirectoryItem item;

    input.read(item.item_name, ItemNameSize);

    char flag = 0;
    input.read(&flag, 1);
    item.isDirectory = (flag != 0);

    item.size = BinaryIo::readInt32(input);
    item.start_cluster = BinaryIo::readInt32(input);
    return item;
}

void DirectoryItem::write(std::ostream& output) const
{
    output.write(item_name, ItemNameSize);

    // stored as one byte, 0 or 1
    const char flag = static_cast<char>(isDirectory);
    output.write(&flag, 1);

    BinaryIo::writeInt32(output, size);
    BinaryIo::writeInt32(output, start_cluster);
}
