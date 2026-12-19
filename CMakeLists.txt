
cmake_minimum_required(VERSION 3.16)

project(SafeZone
    VERSION 1.0
    DESCRIPTION "Linux Process Isolation Sandbox"
    LANGUAGES CXX
)

# Use C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include project header files
include_directories(${PROJECT_SOURCE_DIR}/include)

# Build the SafeZone executable
add_executable(safezone
    src/main.cpp
    src/ProcessManager.cpp
    src/NamespaceManager.cpp
    src/CgroupManager.cpp
)