#include <iostream>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <cstdio>
#include <string>
#include <cerrno>
#include "ProcessManager.h"
#include "NamespaceManager.h"
#include "CgroupManager.h"
#include <fstream>
#include <ctime>

// Parse a whole number within [min, max]; rejects text such as "abc" or "10x"
static bool parseNumber(const char* text, long min, long max, long& out) {
    char* end = nullptr;
    errno = 0;
    long value = std::strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || value < min || value > max)
        return false;
    out = value;
    return true;
}

static volatile sig_atomic_t interrupted = 0;
static void onSignal(int) { interrupted = 1; }

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 6) {
        std::cerr << "Usage: safezone <program> [memory_MB] [max_processes] [time_limit_s]"
                  << std::endl;
        return 1;
    }

    long memoryMB = 256, maxProcesses = 10, timeLimit = 25;
    long cpuPercent = 50;

    // At least 2 processes are needed: the sandbox helper and the program
    if ((argc > 2 && !parseNumber(argv[2], 1, 1048576, memoryMB)) ||
        (argc > 3 && !parseNumber(argv[3], 2, 10000, maxProcesses)) ||
        (argc > 4 && !parseNumber(argv[4], 1, 86400, timeLimit)) ||
        (argc > 5 && !parseNumber(argv[5], 1, 100, cpuPercent))) {
        std::cerr << "Invalid limit: memory 1-1048576 MB, processes 2-10000, "
                     "time 1-86400 s, CPU 1-100%" << std::endl;
        return 1;
    }
    if (access(argv[1], X_OK) != 0) {
        perror(argv[1]);
        return 1;
    }

    // Configure SafeZone resource limits
    if (!CgroupManager::configureLimits(memoryMB, maxProcesses, cpuPercent)) {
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
            // Open the program first, because its folder is about to be hidden
            int programFd = open(argv[1], O_PATH);
            if (programFd == -1) {
                perror(argv[1]);
                _exit(1);
            }
            if (!NamespaceManager::mountProc()) {
                perror("Mounting isolated /proc failed");
                _exit(1);
            }

            std::cout << "Inside SafeZone PID namespace."
                      << std::endl;

            std::cout << "Namespace PID: "
                      << getpid() << std::endl;

            // Execute workload through ProcessManager
            ProcessManager::executeProgram(argv[1], programFd);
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

    signal(SIGINT, onSignal);
    signal(SIGTERM, onSignal);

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

    // Check every 100 ms so short programs report without a 1 s delay
    for (long i = 0; i < timeLimit * 10 && !interrupted; i++) {

        usleep(100000);

        pid_t result = ProcessManager::waitForProcess(
            pid, &status, WNOHANG);

        if (result == -1) {
            perror("waitpid failed");
            return 1;
        }

        if (result == pid) {
            finished = true;
            break;
        }
    }

    if (interrupted) {
        CgroupManager::killAll();
        if (!finished) ProcessManager::waitForProcess(pid, &status);
        std::cout << "Stopped by user." << std::endl;
        return 130;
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
    else if ((WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL) || (WIFEXITED(status) && WEXITSTATUS(status) == 137)) verdict = "Killed";

    long peakMB = peak >= 0 ? peak / (1024 * 1024) : -1;
    std::cout << "\nVerdict: " << verdict << std::endl;
    if (peakMB >= 0)
        std::cout << "Peak memory: " << peakMB << " MB" << std::endl;

    std::ofstream history("safezone_history.csv", std::ios::app);
    // Double any quotes in the path so the CSV row stays valid
    std::string program = argv[1];
    for (size_t pos = 0; (pos = program.find('"', pos)) != std::string::npos; pos += 2)
        program.insert(pos, 1, '"');
    history << std::time(nullptr) << ",\"" << program << "\",\""
            << verdict << "\"," << peakMB << ","
            << (WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status))
            << std::endl;
    if (!history) std::cerr << "Could not save run history" << std::endl;
    return 0;
}