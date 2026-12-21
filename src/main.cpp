
#include <iostream>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <cstdio>
#include <string>
#include "ProcessManager.h"
#include "NamespaceManager.h"
#include "CgroupManager.h"
#include <fstream>
#include <ctime>



int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: safezone <program>" << std::endl;
        return 1;
}
        long memoryMB = argc > 2 ? std::atol(argv[2]) : 256;
        int maxProcesses = argc > 3 ? std::atoi(argv[3]) : 10;
        int timeLimit = argc > 4 ? std::atoi(argv[4]) : 25;
        // Configure SafeZone resource limits
    if (!CgroupManager::configureLimits(memoryMB, maxProcesses)) {
        std::cerr << "Failed to configure cgroup limits."
                  << std::endl;
        return 1;
    }

    std::cout << "SafeZone resource limits configured."
              << std::endl;
    int pipe_fd[2];       // Parent -> Child
    int mapping_fd[2];    // Child -> Parent

    // Create parent-to-child communication pipe
    if (pipe(pipe_fd) == -1) {
        perror("Permission pipe failed");
        return 1;
    }

    // Create child-to-parent communication pipe
    if (pipe(mapping_fd) == -1) {
        perror("Mapping pipe failed");
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return 1;
    }

    std::cout << "SafeZone: Starting sandbox..." << std::endl;

    pid_t pid = ProcessManager::createProcess();

    if (pid == -1) {
        perror("fork failed");
        return 1;
    }

    // ==========================================
    // CHILD PROCESS
    // ==========================================

    if (pid == 0) {

        close(pipe_fd[1]);
        close(mapping_fd[0]);

        char permission;

        // Wait until parent places this process in cgroup
        ssize_t bytes = read(pipe_fd[0], &permission, 1);

        if (bytes != 1 || permission != 'G') {
            std::cerr << "Cgroup placement failed!" << std::endl;
            _exit(125);
        }

        std::cout << "Child placed in SafeZone cgroup."
                  << std::endl;

        // Create user namespace
        if (!NamespaceManager::createUserNamespace()) {
            perror("User namespace creation failed");
            _exit(1);
}

        // Tell parent that user namespace is ready
        char ready = 'R';

        if (write(mapping_fd[1], &ready, 1) != 1) {
            perror("Mapping notification failed");
            _exit(1);
        }

        close(mapping_fd[1]);

        // Wait for parent to finish UID/GID mappings
        bytes = read(pipe_fd[0], &permission, 1);

        close(pipe_fd[0]);

        if (bytes != 1 || permission != 'M') {
            std::cerr << "UID/GID mapping failed!" << std::endl;
            _exit(1);
        }

        std::cout << "User namespace created and mapped."
                  << std::endl;

                // Create additional namespaces
        if (!NamespaceManager::createAdditionalNamespaces()) {
            perror("Additional namespace setup failed");
            _exit(1);
        }

        std::cout << "UTS, network, mount and PID namespaces created."
                  << std::endl;

        // Enter the new PID namespace.
        // The child created by this fork becomes PID 1.
        pid_t namespace_pid = ProcessManager::createProcess();

        if (namespace_pid == -1) {
            perror("Namespace fork failed");
            _exit(1);
        }

        // Namespace-init process (PID 1)
        if (namespace_pid == 0) {

            // Mount a fresh /proc for the new PID namespace
            if (!NamespaceManager::mountProc()) {
                perror("Mounting isolated /proc failed");
                _exit(1);
}

            std::cout << "Inside SafeZone PID namespace."
                      << std::endl;

            std::cout << "Namespace PID: "
                      << getpid() << std::endl;

            // Execute workload
            // Execute workload through ProcessManager
ProcessManager::executeProgram(argv[1]);
        }

        // Intermediate child waits for namespace PID 1
        int namespace_status = 0;

        if (ProcessManager::waitForProcess(
        namespace_pid, &namespace_status) == -1) {
            perror("Namespace wait failed");
            _exit(1);
}

        if (WIFEXITED(namespace_status)) {
            _exit(WEXITSTATUS(namespace_status));
        }

        if (WIFSIGNALED(namespace_status)) {
            _exit(128 + WTERMSIG(namespace_status));
        }

        _exit(1);
    }

    // ==========================================
    // PARENT PROCESS
    // ==========================================

    close(pipe_fd[0]);
    close(mapping_fd[1]);

    std::cout << "Parent PID: " << getpid() << std::endl;
    std::cout << "Child PID: " << pid << std::endl;

    // Place child into SafeZone cgroup
    if (!CgroupManager::addProcess(pid)) {

        char deny = 'N';
        write(pipe_fd[1], &deny, 1);

        close(pipe_fd[1]);
        close(mapping_fd[0]);

        ProcessManager::waitForProcess(pid, nullptr);
        return 1;
    }

    std::cout << "Child successfully assigned to cgroup."
              << std::endl;



    // Allow child to create user namespace
    char permission = 'G';

    if (write(pipe_fd[1], &permission, 1) != 1) {
        perror("Failed to send permission");

        ProcessManager::terminateProcess(pid);
        ProcessManager::waitForProcess(pid, nullptr);

        return 1;
    }

    // Wait for child to confirm user namespace creation
    char ready;

    ssize_t bytes = read(mapping_fd[0], &ready, 1);

    close(mapping_fd[0]);

    if (bytes != 1 || ready != 'R') {

        std::cerr << "User namespace creation failed!"
                  << std::endl;

        ProcessManager::terminateProcess(pid);
        ProcessManager::waitForProcess(pid, nullptr);

        return 1;
    }

    std::cout << "Child user namespace is ready."
              << std::endl;

    // ==========================================
    // UID/GID MAPPING
    // ==========================================

// Configure UID and GID mappings
    if (!NamespaceManager::configureUidGidMappings(pid)) {

        std::cerr << "Failed to configure UID/GID mappings."
                << std::endl;

        ProcessManager::terminateProcess(pid);
        close(pipe_fd[1]);
        ProcessManager::waitForProcess(pid, nullptr);

        return 1;
    }

    std::cout << "UID and GID mappings configured."
            << std::endl;

    // Tell child that mappings are complete
    permission = 'M';

    if (write(pipe_fd[1], &permission, 1) != 1) {
        perror("Failed to send mapping confirmation");

        ProcessManager::terminateProcess(pid);
        close(pipe_fd[1]);
        ProcessManager::waitForProcess(pid, nullptr);

        return 1;
    }

    close(pipe_fd[1]);

    // ==========================================
    // EXECUTION TIMEOUT
    // ==========================================

    std::cout << "SafeZone workload started."
              << std::endl;

    bool finished = false;
    int status = 0;

    for (int i = 0; i< timeLimit; i++) {

        sleep(1);

        pid_t result = ProcessManager::waitForProcess(
    pid, &status, WNOHANG
);

        if (result == -1) {
            perror("waitpid failed");
            return 1;
        }

        if (result == pid) {
            finished = true;
            break;
        }
    }

    if (finished) {

        if (WIFEXITED(status)) {

            std::cout << "Child exited normally with code: "
                      << WEXITSTATUS(status)
                      << std::endl;
        }
        else if (WIFSIGNALED(status)) {

            std::cout << "Child terminated by signal: "
                      << WTERMSIG(status)
                      << std::endl;
        }
    }

    // Timeout handling
    if (!finished) {

        std::cout << "Timeout exceeded! Terminating child..."
                  << std::endl;

        if (!CgroupManager::killAll()) {
        perror("Process termination failed");
        return 1;
}

        if (ProcessManager::waitForProcess(pid, &status) == -1) {
        perror("waitpid failed");
        return 1;
}

        std::cout << "Child terminated by SafeZone."
                  << std::endl;
    }

     long oomKills = CgroupManager::readValue("memory.events", "oom_kill");
     long pidHits = CgroupManager::readValue("pids.events", "max");
    long peak = CgroupManager::readValue("memory.peak");

        std::string verdict = "Program failed";
    if (!finished) verdict = "Blocked: time limit";
    else if (oomKills > 0) verdict = "Blocked: memory limit";
    else if (pidHits > 0) verdict = "Blocked: process limit";
    else if (WIFEXITED(status) && WEXITSTATUS(status) == 0) verdict = "Completed";

    long peakMB = peak >= 0 ? peak / (1024 * 1024) : -1;
    std::cout << "\nVerdict: " << verdict << std::endl;
    if (peakMB >= 0)
        std::cout << "Peak memory: " << peakMB << " MB" << std::endl;

    std::ofstream history("safezone_history.csv", std::ios::app);
    history << std::time(nullptr) << ",\"" << argv[1] << "\",\""
            << verdict << "\"," << peakMB << std::endl;
    if (!history) std::cerr << "Could not save run history" << std::endl;
    return 0;
}
