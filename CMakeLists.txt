cmake_minimum_required(VERSION 3.14)

project(wol VERSION 1.1.0 DESCRIPTION "Wake-on-LAN utility" LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(WOL_BUILD_TESTS "Build the tests (needs GoogleTest)" OFF)
option(WOL_WERROR "Treat compiler warnings as errors" OFF)
option(WOL_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(WOL_COVERAGE "Build for coverage measurement" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(wol_core STATIC
    src/magicpacket.cpp
    src/wolapplication.cpp
    src/wolsocket.cpp)
target_include_directories(wol_core PUBLIC include)
target_compile_definitions(wol_core PUBLIC WOL_VERSION="${PROJECT_VERSION}")
target_compile_options(wol_core PUBLIC
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast
    $<$<BOOL:${WOL_WERROR}>:-Werror>)
if(WOL_SANITIZE)
    set(sanitizers -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    target_compile_options(wol_core PUBLIC ${sanitizers})
    target_link_options(wol_core PUBLIC ${sanitizers})
endif()
if(WOL_COVERAGE)
    target_compile_options(wol_core PUBLIC --coverage -O0)
    target_link_options(wol_core PUBLIC --coverage)
endif()

add_executable(wol src/main.cpp)
target_link_libraries(wol PRIVATE wol_core)

include(GNUInstallDirs)
install(TARGETS wol RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(WOL_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
