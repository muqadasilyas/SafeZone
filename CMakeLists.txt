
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
add_executable(pid_test tests/pid_test.cpp)
add_executable(memory_test tests/memory_test.cpp)
add_executable(loop_test tests/loop_test.cpp)
add_executable(write_test tests/write_test.cpp)
target_link_libraries(safezone PRIVATE seccomp)
add_executable(syscall_test tests/syscall_test.cpp)