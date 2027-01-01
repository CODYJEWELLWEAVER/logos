cmake_minimum_required(VERSION 3.30)

project(logos LANGUAGES CXX)

option(LOGOS_BUILD_MODULE "Build the logos::module C++26 module target" ON)
option(LOGOS_BUILD_EXAMPLES "Build logos example executables" ${PROJECT_IS_TOP_LEVEL})
option(LOGOS_BUILD_TESTS "Build logos test suite" ${PROJECT_IS_TOP_LEVEL})

add_library(logos STATIC
    src/logos.cpp
    src/sink.cpp
)
add_library(logos::logos ALIAS logos)

target_include_directories(logos
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(logos PUBLIC cxx_std_26)
target_compile_options(logos PRIVATE -Wall -Wextra)
set_target_properties(logos PROPERTIES CXX_SCAN_FOR_MODULES OFF)

if(LOGOS_BUILD_MODULE)
    add_library(logos_module STATIC)
    add_library(logos::module ALIAS logos_module)
    target_sources(logos_module
        PUBLIC
            FILE_SET cxx_modules TYPE CXX_MODULES
            BASE_DIRS src
            FILES
                src/logos.cppm
    )
    target_link_libraries(logos_module PUBLIC logos::logos)
    target_compile_options(logos_module PRIVATE -Wall -Wextra)
endif()

if(LOGOS_BUILD_EXAMPLES)
    add_executable(example_header example/header_app.cpp)
    target_link_libraries(example_header PRIVATE logos::logos)
    target_compile_options(example_header PRIVATE -Wall -Wextra)
    set_target_properties(example_header PROPERTIES CXX_SCAN_FOR_MODULES OFF)

    if(LOGOS_BUILD_MODULE)
        add_executable(example_module example/module_app.cpp)
        target_link_libraries(example_module PRIVATE logos::module)
        target_compile_options(example_module PRIVATE -Wall -Wextra)
    endif()
endif()

if(LOGOS_BUILD_TESTS)
    enable_testing()

    add_executable(test_header tests/test_header.cpp)
    target_link_libraries(test_header PRIVATE logos::logos)
    target_compile_options(test_header PRIVATE -Wall -Wextra)
    set_target_properties(test_header PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    add_test(NAME logos.header COMMAND test_header)

    if(LOGOS_BUILD_MODULE)
        add_executable(test_module tests/test_module.cpp)
        target_link_libraries(test_module PRIVATE logos::module)
        target_compile_options(test_module PRIVATE -Wall -Wextra)
        add_test(NAME logos.module COMMAND test_module)

        add_library(mixed_helper STATIC tests/mixed/helper.cpp)
        target_link_libraries(mixed_helper PUBLIC logos::logos)
        target_compile_options(mixed_helper PRIVATE -Wall -Wextra)
        set_target_properties(mixed_helper PROPERTIES CXX_SCAN_FOR_MODULES OFF)

        add_executable(test_mixed tests/mixed/main.cpp)
        target_link_libraries(test_mixed PRIVATE mixed_helper logos::module)
        target_compile_options(test_mixed PRIVATE -Wall -Wextra)
        add_test(NAME logos.mixed COMMAND test_mixed)
    endif()
endif()
