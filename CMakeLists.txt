cmake_minimum_required(VERSION 3.16)
project(passvault LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium)
pkg_check_modules(SQLITE3 REQUIRED IMPORTED_TARGET sqlite3)

add_library(passvault_core STATIC
    src/crypto/SecureKey.cpp
    src/crypto/Crypto.cpp
    src/core/Entry.cpp
    src/core/Vault.cpp
    src/storage/SqliteStore.cpp)

target_include_directories(passvault_core PUBLIC src)
target_link_libraries(passvault_core PUBLIC pkgConfig::SODIUM PkgConfig::SQLITE3)
target_compile_options(passvault_core PUBLIC -Wall _Wextra -Wpedantic)

add_executable(passvailt src/main.cpp src/cli/Cli.cpp src/cli/Terminal.cpp)
target_link_libraries(passvault PRIVATE passvault_core)