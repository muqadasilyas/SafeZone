# SafeZone — Process Isolation Sandbox

<p align="center">
  <strong>A Linux-based process isolation sandbox for controlled program execution.</strong>
  <br />
  Explore process management, Linux namespaces, cgroups v2, and resource monitoring through systems programming.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Language-C%2B%2B-blue?style=for-the-badge&logo=cplusplus" alt="C++" />
  <img src="https://img.shields.io/badge/Platform-Linux-orange?style=for-the-badge&logo=linux" alt="Linux" />
  <img src="https://img.shields.io/badge/Build-CMake-red?style=for-the-badge&logo=cmake" alt="CMake" />
  <img src="https://img.shields.io/badge/GUI-Qt%206-green?style=for-the-badge&logo=qt" alt="Qt 6" />
  <img src="https://img.shields.io/badge/Environment-Ubuntu%20%7C%20WSL2-purple?style=for-the-badge" alt="Ubuntu WSL2" />
</p>

---

## Overview

**SafeZone** is an educational Linux-based process isolation sandbox designed to execute programs in a controlled environment with configurable resource limits.

The project demonstrates how Linux system-level mechanisms can be used to isolate processes, manage system resources, enforce execution limits, and monitor program behavior.

It combines a C++ sandbox engine with Linux isolation technologies and a Qt 6 desktop interface.

## Project Objectives

- Create and execute programs as isolated child processes.
- Explore Linux namespaces for process isolation.
- Apply CPU, memory and process limits through cgroups v2.
- Enforce execution timeouts to prevent processes from running indefinitely.
- Monitor process execution and resource consumption.
- Develop a graphical user interface using Qt 6.
- Demonstrate practical Linux systems programming concepts.

## Key Features

| Feature | Description |
|---|---|
| Process Management | Executes programs in separate child processes. |
| Namespace Isolation | User, PID, mount, network and UTS namespaces. |
| Filesystem Protection | Read-only filesystem with a private `/tmp`. |
| System Call Filtering | Seccomp blocklist for dangerous system calls. |
| Resource Control | CPU, memory and process limits using cgroups v2. |
| Execution Timeout | Stops programs that run too long. |
| Live Monitoring | Real-time CPU, memory and process graphs. |
| Execution History | Verdict, exit code and peak memory for each run. |
| Graphical Interface | Overview, Run, Monitoring, Logs and Settings pages in Qt 6. |

## Technology Stack

| Technology | Purpose |
|---|---|
| C++17 | Core sandbox engine and process management |
| Linux / Ubuntu | Primary execution environment |
| Linux Namespaces | Process isolation |
| cgroups v2 | CPU, memory and process resource management |
| libseccomp | System call filtering |
| CMake | Build configuration and project compilation |
| Qt 6 | Graphical user interface |
| Git & GitHub | Version control and collaboration |

## Project Architecture

SafeZone is designed around the following execution flow:

```text
          User
           |
           v
    Program Selection
           |
           v
    Sandbox Controller
           |
           v
     Process Creation
           |
           v
    Isolation & Limits
     /             \
    v               v
Namespaces       cgroups v2
    \               /
     v             v
     Controlled Execution
              |
              v
      Monitoring & Logging
              |
              v
        Execution Result
```

## Project Structure

```text
SafeZone/
│
├── gui/           # Qt 6 interface
├── include/       # Header files
├── src/           # Sandbox engine
├── tests/         # Test programs
│
├── CMakeLists.txt
├── .gitignore
└── README.md
```

## Development Environment

- **Operating System:** Ubuntu on WSL2
- **Programming Language:** C++
- **Build System:** CMake
- **GUI Framework:** Qt 6
- **Version Control:** Git

### Prerequisites

```bash
sudo apt install build-essential cmake git libseccomp-dev qt6-base-dev
```

> **Note:** SafeZone needs cgroups v2 and a systemd user session. On WSL2, systemd must be enabled.

## Getting Started

### 1. Clone the Repository

```bash
git clone https://github.com/muqadasilyas/SafeZone.git
```

### 2. Navigate to the Project

```bash
cd SafeZone
```

### 3. Build the Project

```bash
cmake -S . -B build
cmake --build build
```

### 4. Run the Application

```bash
./build/safezone_gui
```

The engine can also be used from the terminal:

```bash
systemd-run --user --scope ./build/safezone <program> [memory_MB] [max_processes] [time_limit_s]
```

Defaults are 256 MB, 10 processes and 25 seconds. CPU is limited to 50% of one core.

## Test Programs

| Program | Expected Result |
|---|---|
| `write_test` | Write blocked, Completed |
| `syscall_test` | `unshare` blocked, Completed |
| `loop_test` | Blocked: time limit |
| `memory_test` | Blocked: memory limit |
| `pid_test` | Blocked: process limit |

## Development Roadmap

| Task | Status |
|---|---|
| Project setup and build configuration | Done |
| Process creation and execution | Done |
| Linux namespace isolation | Done |
| CPU, memory and process limits | Done |
| Execution timeout and termination | Done |
| Process monitoring and logging | Done |
| Qt 6 graphical interface | Done |
| Integration and testing | Done |

## Security Considerations

SafeZone is an educational systems programming project, not a production-ready security boundary.

- Linux namespaces provide isolation mechanisms but do not guarantee complete security.
- cgroups v2 manage resource consumption but do not independently prevent all malicious behavior.
- Home folders and Windows drives are hidden, but system files can still be read.
- All runs share one cgroup, so run only one instance at a time.
- Additional security controls are necessary for safely executing untrusted programs.

**Never use SafeZone to execute untrusted or malicious programs on a system containing sensitive data.**

## Project Purpose

SafeZone is developed as an academic project to explore Linux process management, operating system isolation, resource allocation, and systems programming through practical implementation.

The project aims to connect theoretical operating system concepts with real-world Linux mechanisms.

---

<p align="center">
  <strong>SafeZone — Controlled Execution. Isolated Processes.</strong>
  <br />
  <sub>Built for learning Linux systems programming.</sub>
</p>
