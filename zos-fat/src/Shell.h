#pragma once

#include <cstddef>
#include <istream>
#include <map>
#include <string>
#include <vector>

#include "Image.h"

/// Reads commands line by line and calls their handlers.
class Shell
{
private:
    using Args = std::vector<std::string>;
    using Handler = void (Shell::*)(const Args&);

    struct Command
    {
        std::size_t minArgs;  // fewest arguments
        std::size_t maxArgs;  // most arguments
        bool requiresFormat;  // refused until the filesystem is formatted
        Handler handler;      // function that does the command
    };

    std::string m_imagePath;                    // host file with the filesystem
    std::map<std::string, Command> m_commands;  // command name -> how to run it
    Image m_image;                              // loaded only when formatted
    std::vector<std::string> m_currentPath;     // current directory as names from root, empty = root
    bool m_running = true;                      // false after exit
    int m_loadDepth = 0;                        // how many load commands are running

    /// Runs one command line.
    void executeLine(const std::string& line);
    /// Writes data as a new file into the directory in parentCluster.
    void addFile(std::int32_t parentCluster, const std::string& name, const std::vector<char>& data);
    /// Removes the item with the name from the directory in parentCluster.
    void removeItem(std::int32_t parentCluster, const std::string& name);

    void handleFormat(const Args& args); // format 600MB - new empty filesystem
    void handleCd(const Args& args);     // cd a - change the current directory
    void handleLs(const Args& args);     // ls [a] - list a directory
    void handleMkdir(const Args& args);  // mkdir a - new directory
    void handleRmdir(const Args& args);  // rmdir a - remove an empty directory
    void handleCat(const Args& args);    // cat s1 - print a file
    void handleIncp(const Args& args);   // incp host s1 - copy a host file in
    void handleRm(const Args& args);     // rm s1 - remove a file
    void handleCp(const Args& args);     // cp s1 s2 - copy a file
    void handleMv(const Args& args);     // mv s1 s2 - move or rename a file
    void handleInfo(const Args& args);   // info s1 - clusters of a file or directory
    void handleOutcp(const Args& args);  // outcp s1 host - copy a file out to the host
    void handleLoad(const Args& args);   // load script - run commands from a host file
    void handleDefrag(const Args& args); // defrag s1 - move a file to consecutive clusters
    void handlePwd(const Args& args);    // pwd - print the current directory
    void handleExit(const Args& args);   // exit - end the program

public:
    explicit Shell(std::string imagePath);

    /// Runs commands from the input until exit or end of input.
    void run(std::istream& input);
};
