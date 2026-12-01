cmake_minimum_required(VERSION 3.16)
project(zos_fat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(fat_core STATIC
    src/BinaryIo.cpp
    src/Description.cpp
    src/Directory.cpp
    src/DirectoryItem.cpp
    src/DiskSizeParser.cpp
    src/FatTable.cpp
    src/Image.cpp
    src/Path.cpp
    src/Resolver.cpp
)
target_include_directories(fat_core PUBLIC src)

add_executable(zos-fat
    src/main.cpp
    src/Shell.cpp
)
target_link_libraries(zos-fat PRIVATE fat_core)
