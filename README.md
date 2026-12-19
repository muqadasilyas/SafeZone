
# SafeZone — Process Isolation Sandbox

SafeZone is a Linux-based process isolation sandbox designed to execute programs in a controlled environment with configurable resource limits.

The project aims to demonstrate Linux systems programming concepts through process management, namespaces, cgroups v2, and execution monitoring.

## Objectives

- Execute programs as isolated child processes.
- Explore Linux namespaces for process isolation.
- Apply CPU and memory limits using cgroups v2.
- Enforce execution timeouts.
- Monitor process execution and resource usage.
- Provide a graphical interface using Qt 6.

## Technology Stack

| Technology | Purpose |
|---|---|
| C++ | Core sandbox engine |
| Linux / Ubuntu | Execution environment |
| Linux Namespaces | Process isolation |
| cgroups v2 | Resource management |
| CMake | Build system |
| Qt 6 | Graphical interface |
| Git & GitHub | Version control |

## Project Structure

```text
SafeZone/
├── include/       # Header files
├── src/           # Source code
├── tests/         # Test cases
├── docs/          # Documentation
├── .gitignore
└── README.md
```

## Development Roadmap

- [ ] Project setup and build configuration
- [ ] Process creation and execution
- [ ] Linux namespace isolation
- [ ] CPU and memory resource limits
- [ ] Execution timeout and termination
- [ ] Process monitoring and logging
- [ ] Qt 6 graphical interface
- [ ] Integration and testing

## Platform

Developed and tested in Ubuntu on WSL2.

## Disclaimer

SafeZone is an educational systems programming project. Linux namespaces and cgroups alone do not provide complete security against malicious programs. Production-grade isolation requires additional security controls and careful configuration.
