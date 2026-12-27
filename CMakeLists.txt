cmake_minimum_required(VERSION 3.16)

project(SafeZone
    VERSION 1.0
    DESCRIPTION "Linux Process Isolation Sandbox"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(${PROJECT_SOURCE_DIR}/include)

# Sandbox engine
add_executable(safezone
    src/main.cpp
    src/ProcessManager.cpp
    src/NamespaceManager.cpp
    src/CgroupManager.cpp
)
target_link_libraries(safezone PRIVATE seccomp)

# Qt 6 GUI (CgroupManager is reused to read live statistics)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(safezone_gui
    gui/main.cpp
    gui/MainWindow.cpp
    gui/MainWindow.h
    src/CgroupManager.cpp
)
target_link_libraries(safezone_gui PRIVATE Qt6::Widgets)

# Test workloads
foreach(name pid_test memory_test loop_test write_test syscall_test
             cpu_test timeout_test namespace_test network_test hide_test)
    add_executable(${name} tests/${name}.cpp)
endforeach()