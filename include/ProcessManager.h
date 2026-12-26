
#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include <sys/types.h>

class ProcessManager {

public:

    // Create a child process
    static pid_t createProcess();

    // Execute a program inside the child process
    static void executeProgram(const char* path, int fd);

    // Wait for a process to finish
    static int waitForProcess(pid_t pid, int* status, int options = 0);

    // Terminate a process
    static bool terminateProcess(pid_t pid);
};

#endif
