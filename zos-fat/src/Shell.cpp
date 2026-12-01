#include "Shell.h"
#include "Directory.h"
#include "DiskSizeParser.h"
#include "FatConstants.h"
#include "Path.h"
#include "Resolver.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <limits>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

// maximum nesting of load commands
constexpr int MaxLoadDepth = 10;

Shell::Shell(std::string imagePath)
{
    m_imagePath = std::move(imagePath);

    m_commands = {
        {"cp",     {2, 2, true,  &Shell::handleCp}},
        {"mv",     {2, 2, true,  &Shell::handleMv}},
        {"rm",     {1, 1, true,  &Shell::handleRm}},
        {"mkdir",  {1, 1, true,  &Shell::handleMkdir}},
        {"rmdir",  {1, 1, true,  &Shell::handleRmdir}},
        {"ls",     {0, 1, true,  &Shell::handleLs}},
        {"cat",    {1, 1, true,  &Shell::handleCat}},
        {"cd",     {1, 1, true,  &Shell::handleCd}},
        {"pwd",    {0, 0, true,  &Shell::handlePwd}},
        {"info",   {1, 1, true,  &Shell::handleInfo}},
        {"incp",   {2, 2, true,  &Shell::handleIncp}},
        {"outcp",  {2, 2, true,  &Shell::handleOutcp}},
        {"defrag", {1, 1, true,  &Shell::handleDefrag}},
        {"load",   {1, 1, true,  &Shell::handleLoad}},
        {"format", {1, 1, false, &Shell::handleFormat}},
        {"exit",   {0, 0, false, &Shell::handleExit}},
    };

    // load an existing filesystem
    try
    {
        m_image.load(m_imagePath);
    }
    catch (const std::exception&)
    {
    }
}

void Shell::run(std::istream& input)
{
    std::string line;

    while (m_running)
    {
        std::cout << "> " << std::flush;

        if (!std::getline(input, line))
        {
            break;
        }

        executeLine(line);
    }
}

void Shell::executeLine(const std::string& line)
{
    // split by whitespace, including '\r'
    std::istringstream tokens(line);
    std::string name;

    if (!(tokens >> name))
    {
        return;
    }

    Args args;
    for (std::string arg; tokens >> arg;)
    {
        args.push_back(arg);
    }

    const auto found = m_commands.find(name);

    if (found == m_commands.end())
    {
        std::cout << "UNKNOWN COMMAND\n";
        return;
    }

    const Command& command = found->second;

    // checked before the argument count
    if (command.requiresFormat && !m_image.isLoaded())
    {
        std::cout << "FILESYSTEM NOT FORMATTED\n";
        return;
    }
    if (args.size() < command.minArgs || args.size() > command.maxArgs)
    {
        std::cout << "INVALID ARGUMENTS\n";
        return;
    }

    try
    {
        (this->*command.handler)(args);
    }
    catch (const std::exception& e)
    {
        std::cout << "ERROR: " << e.what() << "\n";
    }
}

void Shell::handleFormat(const Args& args)
{
    try
    {
        // check the size before closing the image
        const std::int32_t diskSize = DiskSizeParser::parse(args[0]);

        m_image.close();
        Image::createFile(m_imagePath, diskSize);
        m_image.load(m_imagePath);
        m_currentPath.clear();

        std::cout << "OK\n";
    }
    catch (const std::exception&)
    {
        std::cout << "CANNOT CREATE FILE\n";

        // try to reopen the previous filesystem
        if (!m_image.isLoaded())
        {
            try
            {
                m_image.load(m_imagePath);
            }
            catch (const std::exception&)
            {
            }
        }
    }
}

void Shell::handleExit(const Args&)
{
    m_running = false;
}

void Shell::handlePwd(const Args&)
{
    std::string path;
    for (const std::string& name : m_currentPath)
    {
        path += "/" + name;
    }

    std::cout << (path.empty() ? "/" : path) << "\n";
}

void Shell::handleCd(const Args& args)
{
    const std::vector<std::string> names = Path::split(args[0], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);

    if (!result.found || !result.item.isDirectory)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }

    m_currentPath = names;
    std::cout << "OK\n";
}

void Shell::handleLs(const Args& args)
{
    const std::string path = args.empty() ? "." : args[0];
    const ResolveResult result = Resolver::resolve(m_image, Path::split(path, m_currentPath));

    if (!result.found || !result.item.isDirectory)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }

    for (const DirectoryItem& item : Directory::readItems(m_image.readCluster(result.item.start_cluster)))
    {
        std::cout << (item.isDirectory ? "DIR: " : "FILE: ") << item.getName() << "\n";
    }
}

void Shell::handleMkdir(const Args& args)
{
    const std::vector<std::string> names = Path::split(args[0], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);

    if (!result.parentFound)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }
    if (result.found)
    {
        std::cout << "EXIST\n";
        return;
    }

    DirectoryItem item;
    item.setName(names.back());
    item.isDirectory = true;

    // check for a free slot before allocating
    std::vector<DirectoryItem> items = Directory::readItems(m_image.readCluster(result.parentCluster));
    if (items.size() >= static_cast<std::size_t>(FatConstants::ItemsPerCluster))
    {
        throw std::runtime_error("Directory is full.");
    }

    item.start_cluster = m_image.allocateChain(1)[0];
    // clear old data in the cluster
    m_image.writeCluster(item.start_cluster, Directory::writeItems({}));

    items.push_back(item);
    m_image.writeCluster(result.parentCluster, Directory::writeItems(items));
    std::cout << "OK\n";
}

void Shell::addFile(std::int32_t parentCluster, const std::string& name, const std::vector<char>& data)
{
    // check the name and free slot before allocating
    DirectoryItem item;
    item.setName(name);
    item.size = static_cast<std::int32_t>(data.size());

    std::vector<DirectoryItem> items = Directory::readItems(m_image.readCluster(parentCluster));
    if (items.size() >= static_cast<std::size_t>(FatConstants::ItemsPerCluster))
    {
        throw std::runtime_error("Directory is full.");
    }

    // data first, then the item
    item.start_cluster = m_image.writeData(data);
    items.push_back(item);
    m_image.writeCluster(parentCluster, Directory::writeItems(items));
}

void Shell::removeItem(std::int32_t parentCluster, const std::string& name)
{
    std::vector<DirectoryItem> items = Directory::readItems(m_image.readCluster(parentCluster));
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].getName() == name)
        {
            items.erase(items.begin() + i);
            break;
        }
    }
    m_image.writeCluster(parentCluster, Directory::writeItems(items));
}

void Shell::handleRmdir(const Args& args)
{
    const std::vector<std::string> names = Path::split(args[0], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);

    if (!result.found || !result.item.isDirectory)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }
    if (names.empty())
    {
        throw std::runtime_error("Root cannot be removed.");
    }
    if (!Directory::readItems(m_image.readCluster(result.item.start_cluster)).empty())
    {
        std::cout << "NOT EMPTY\n";
        return;
    }

    // check the chain before any change
    m_image.getChain(result.item.start_cluster);

    // item first, then the cluster
    removeItem(result.parentCluster, names.back());
    m_image.freeChain(result.item.start_cluster);

    if (m_currentPath == names)
    {
        m_currentPath.pop_back();
    }
    std::cout << "OK\n";
}

void Shell::handleCat(const Args& args)
{
    const ResolveResult result = Resolver::resolve(m_image, Path::split(args[0], m_currentPath));

    if (!result.found || result.item.isDirectory)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }

    const std::vector<char> data = m_image.readData(result.item.start_cluster, result.item.size);
    std::cout.write(data.data(), data.size());
    std::cout << "\n";
}

void Shell::handleIncp(const Args& args)
{
    // regular files only, not directories
    std::ifstream input(args[0], std::ios::binary);
    if (!std::filesystem::is_regular_file(args[0]) || !input)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }
    // size is stored as int32
    const std::uintmax_t size = std::filesystem::file_size(args[0]);
    if (size > static_cast<std::uintmax_t>(std::numeric_limits<std::int32_t>::max()))
    {
        throw std::runtime_error("File is too big.");
    }
    std::vector<char> data(size);
    input.read(data.data(), data.size());

    const std::vector<std::string> names = Path::split(args[1], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);

    if (!result.parentFound)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }
    if (result.found)
    {
        std::cout << "EXIST\n";
        return;
    }

    addFile(result.parentCluster, names.back(), data);
    std::cout << "OK\n";
}

void Shell::handleRm(const Args& args)
{
    const std::vector<std::string> names = Path::split(args[0], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);

    if (!result.found || result.item.isDirectory)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }

    // check the chain before any change
    m_image.getChain(result.item.start_cluster);

    removeItem(result.parentCluster, names.back());
    m_image.freeChain(result.item.start_cluster);
    std::cout << "OK\n";
}

void Shell::handleCp(const Args& args)
{
    const ResolveResult source = Resolver::resolve(m_image, Path::split(args[0], m_currentPath));
    if (!source.found || source.item.isDirectory)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }

    const std::vector<std::string> names = Path::split(args[1], m_currentPath);
    const ResolveResult target = Resolver::resolve(m_image, names);
    if (!target.parentFound)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }
    if (target.found)
    {
        std::cout << "EXIST\n";
        return;
    }

    addFile(target.parentCluster, names.back(), m_image.readData(source.item.start_cluster, source.item.size));
    std::cout << "OK\n";
}

void Shell::handleMv(const Args& args)
{
    const std::vector<std::string> sourceNames = Path::split(args[0], m_currentPath);
    const ResolveResult source = Resolver::resolve(m_image, sourceNames);
    if (!source.found || source.item.isDirectory)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }

    const std::vector<std::string> names = Path::split(args[1], m_currentPath);
    const ResolveResult target = Resolver::resolve(m_image, names);
    if (!target.parentFound)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }
    if (target.found)
    {
        std::cout << "EXIST\n";
        return;
    }

    // only the item is moved
    DirectoryItem item = source.item;
    item.setName(names.back());
    std::vector<DirectoryItem> items = Directory::readItems(m_image.readCluster(target.parentCluster));

    if (target.parentCluster == source.parentCluster)
    {
        for (DirectoryItem& existing : items)
        {
            if (existing.getName() == sourceNames.back())
            {
                existing = item;
            }
        }
    }
    else
    {
        if (items.size() >= static_cast<std::size_t>(FatConstants::ItemsPerCluster))
        {
            throw std::runtime_error("Directory is full.");
        }
        // remove from source first, then add to target
        removeItem(source.parentCluster, sourceNames.back());
        items.push_back(item);
    }

    m_image.writeCluster(target.parentCluster, Directory::writeItems(items));
    std::cout << "OK\n";
}

void Shell::handleInfo(const Args& args)
{
    const std::vector<std::string> names = Path::split(args[0], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);

    if (!result.found)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }

    const std::string name = names.empty() ? "/" : result.item.getName();

    // directory has one cluster
    if (result.item.isDirectory)
    {
        std::cout << name << " - dir - cluster - " << result.item.start_cluster << "\n";
        return;
    }

    // check the chain before printing
    const std::vector<std::int32_t> chain = m_image.getChain(result.item.start_cluster);
    std::cout << name << " - file - velikost: " << result.item.size << "B - ";
    for (std::size_t i = 0; i < chain.size(); ++i)
    {
        std::cout << (i > 0 ? "," : "") << chain[i];
    }
    std::cout << "\n";
}

void Shell::handleOutcp(const Args& args)
{
    const ResolveResult result = Resolver::resolve(m_image, Path::split(args[0], m_currentPath));
    if (!result.found || result.item.isDirectory)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }
    const std::vector<char> data = m_image.readData(result.item.start_cluster, result.item.size);

    // missing directory or target is a directory
    std::ofstream output(args[1], std::ios::binary | std::ios::trunc);
    if (!output)
    {
        std::cout << "PATH NOT FOUND\n";
        return;
    }
    output.write(data.data(), data.size());
    if (!output)
    {
        throw std::runtime_error("Cannot write the host file.");
    }
    std::cout << "OK\n";
}

void Shell::handleLoad(const Args& args)
{
    std::ifstream script(args[0]);
    if (!std::filesystem::is_regular_file(args[0]) || !script)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }
    if (m_loadDepth >= MaxLoadDepth)
    {
        throw std::runtime_error("Scripts are nested too deep.");
    }

    std::cout << "OK\n";

    // run the script line by line
    ++m_loadDepth;
    for (std::string line; m_running && std::getline(script, line);)
    {
        executeLine(line);
    }
    --m_loadDepth;
}

void Shell::handleDefrag(const Args& args)
{
    const std::vector<std::string> names = Path::split(args[0], m_currentPath);
    const ResolveResult result = Resolver::resolve(m_image, names);
    if (!result.found || result.item.isDirectory)
    {
        std::cout << "FILE NOT FOUND\n";
        return;
    }

    const std::vector<std::int32_t> chain = m_image.getChain(result.item.start_cluster);
    bool consecutive = true;
    for (std::size_t i = 1; i < chain.size(); ++i)
    {
        if (chain[i] != chain[i - 1] + 1)
        {
            consecutive = false;
        }
    }
    if (consecutive)
    {
        std::cout << "OK\n";
        return;
    }

    // copy the data to consecutive clusters
    const std::vector<char> data = m_image.readData(result.item.start_cluster, result.item.size);
    const std::int32_t newStart = m_image.writeData(data, true);

    std::vector<DirectoryItem> items = Directory::readItems(m_image.readCluster(result.parentCluster));
    for (DirectoryItem& item : items)
    {
        if (item.getName() == names.back())
        {
            item.start_cluster = newStart;
        }
    }
    m_image.writeCluster(result.parentCluster, Directory::writeItems(items));
    m_image.freeChain(result.item.start_cluster);
    std::cout << "OK\n";
}
