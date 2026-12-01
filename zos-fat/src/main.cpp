#include <cstdlib>
#include <exception>
#include <iostream>
#include <new>

#include "Shell.h"

// usage: zos-fat <filesystem_file>
int main(int argc, char* argv[])
{
    try
    {
        if (argc != 2)
        {
            std::cerr << "Usage: zos-fat <filesystem_file>\n";
            return EXIT_FAILURE;
        }

        Shell shell(argv[1]);
        shell.run(std::cin);
        return EXIT_SUCCESS;
    }
    catch (const std::bad_alloc&)
    {
        std::cerr << "Error: Not enough memory.\n";
        return EXIT_FAILURE;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
