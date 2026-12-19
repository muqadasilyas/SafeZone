
#include "ProcessManager.h"

#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <cstdio>
#include <cstdlib>

// Create a child process
pid_t ProcessManager::createProcess() {
    return fork();
}

// Execute a program inside the child process
void ProcessManager::executeProgram(const char* path) {

    execl(path, path, static_cast<char*>(nullptr));

    // This line executes only if execl fails
    perror("Process execution failed");
    _exit(127);
}

// Wait for a process to finish
int ProcessManager::waitForProcess(pid_t pid,
                                   int* status,
                                   int options) {
    return waitpid(pid, status, options);
}

// Terminate a process
bool ProcessManager::terminateProcess(pid_t pid) {
    return kill(pid, SIGKILL) == 0;
}
