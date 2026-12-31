cmake_minimum_required(VERSION 3.30)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")

project(LOGOS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD "26")
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_MODULE_STD ON)

# GCC needs -fmodules to build module partitions; Clang does not support this flag.
add_compile_options("$<$<COMPILE_LANG_AND_ID:CXX,GNU>:-fmodules>")
add_compile_options(-Wall -Wextra)

add_library(logos)
target_sources(logos
    PUBLIC
        FILE_SET logos TYPE CXX_MODULES
        BASE_DIRS src
        FILES
            src/logos.cppm
            src/sink.cppm
            src/color.cppm
            src/severity.cppm
)

add_executable(example example/app.cpp)
target_link_libraries(example PRIVATE logos)
