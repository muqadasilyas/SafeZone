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

It combines a C++ sandbox engine with Linux isolation technologies and aims to provide a graphical interface using Qt 6.

## Project Objectives

- Create and execute programs as isolated child processes.
- Explore Linux namespaces for process isolation.
- Apply CPU and memory restrictions through cgroups v2.
- Enforce execution timeouts to prevent processes from running indefinitely.
- Monitor process execution and resource consumption.
- Develop a graphical user interface using Qt 6.
- Demonstrate practical Linux systems programming concepts.

## Key Features

| Feature | Description |
|---|---|
| Process Management | Execute programs in separate child processes. |
| Namespace Isolation | Explore Linux namespaces to isolate processes. |
| Resource Control | Configure CPU and memory limits using cgroups v2. |
| Execution Timeout | Restrict how long a program can execute. |
| Process Monitoring | Observe process execution and resource usage. |
| Graphical Interface | Provide a user-friendly interface using Qt 6. |

*Features are part of the project scope and development roadmap; implementation status is tracked below.*

## Technology Stack

| Technology | Purpose |
|---|---|
| C++ | Core sandbox engine and process management |
| Linux / Ubuntu | Primary execution environment |
| Linux Namespaces | Process isolation |
| cgroups v2 | CPU and memory resource management |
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
├── include/       # Header files
├── src/           # Core source code
├── tests/         # Test cases
├── docs/          # Project documentation
│
├── .gitignore
└── README.md
```

## Development Environment

SafeZone is being developed in the following environment:

- **Operating System:** Ubuntu on WSL2
- **Programming Language:** C++
- **Build System:** CMake
- **GUI Framework:** Qt 6
- **Version Control:** Git

### Prerequisites

- Ubuntu / Linux environment
- C++ compiler with C++17 support
- CMake
- Qt 6 development libraries
- Git
- Linux kernel support for the required isolation features

> **Note:** cgroups v2 and namespace functionality depend on Linux kernel support and system configuration. WSL2 may have environment-specific limitations.

## Getting Started

### 1. Clone the Repository

```bash
git clone https://github.com/rasibarshad-23/SafeZone.git
```

### 2. Navigate to the Project

```bash
cd SafeZone
```

### 3. Build the Project

Once the CMake configuration and build targets are available:

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

### 4. Run the Application

Run the generated executable according to the configured build target.

*Build and execution commands may be updated as development progresses.*

## Development Roadmap

| Task | Status |
|---|---|
| Project setup and build configuration | Pending |
| Process creation and execution | Pending |
| Linux namespace isolation | Pending |
| CPU and memory resource limits | Pending |
| Execution timeout and termination | Pending |
| Process monitoring and logging | Pending |
| Qt 6 graphical interface | Pending |
| Integration and testing | Pending |

## Security Considerations

SafeZone is an educational systems programming project, not a production-ready security boundary.

- Linux namespaces provide isolation mechanisms but do not guarantee complete security.
- cgroups v2 manage resource consumption but do not independently prevent all malicious behavior.
- Additional security controls are necessary for safely executing untrusted programs.
- Privileged configuration and incorrect isolation settings may introduce security risks.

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
