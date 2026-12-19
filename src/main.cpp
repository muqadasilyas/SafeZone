
#include <iostream>
#include <cstdlib>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <cstdio>
#include <string>
#include <sched.h>
#include <sys/mount.h>
#include "ProcessManager.h"
// SafeZone cgroup location
const std::string CGROUP_PATH =
    "/sys/fs/cgroup/user.slice/user-1000.slice/"
    "user@1000.service/safezone";

// Write a value into a Linux control file
bool write_file(const std::string& path,
                const std::string& value) {

    int fd = open(path.c_str(), O_WRONLY);

    if (fd == -1) {
        perror(("open " + path).c_str());
        return false;
    }

    ssize_t written = write(fd, value.c_str(), value.size());

    close(fd);

    if (written != static_cast<ssize_t>(value.size())) {
        perror(("write " + path).c_str());
        return false;
    }

    return true;
}

int main() {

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
        if (unshare(CLONE_NEWUSER) == -1) {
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
        if (unshare(CLONE_NEWUTS |
                    CLONE_NEWNET |
                    CLONE_NEWNS |
                    CLONE_NEWPID) == -1) {

            perror("Additional namespace creation failed");
            _exit(1);
        }

        // Set isolated hostname
        if (sethostname("SafeZone", 8) == -1) {
            perror("Hostname setup failed");
            _exit(1);
        }

        // Make mount propagation private
        if (mount(nullptr, "/", nullptr,
                  MS_REC | MS_PRIVATE, nullptr) == -1) {

            perror("Private mount setup failed");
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
            if (mount("proc", "/proc", "proc", 0, nullptr) == -1) {
                perror("Mounting isolated /proc failed");
                _exit(1);
            }

            std::cout << "Inside SafeZone PID namespace."
                      << std::endl;

            std::cout << "Namespace PID: "
                      << getpid() << std::endl;

            // Execute workload
            // Execute workload through ProcessManager
ProcessManager::executeProgram("./build/pid_test");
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
    std::string cgroup_file = CGROUP_PATH + "/cgroup.procs";
    std::string child_pid = std::to_string(pid);

    if (!write_file(cgroup_file, child_pid)) {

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

    std::string proc_path = "/proc/" + child_pid;

    // Disable setgroups before writing gid_map
    if (!write_file(proc_path + "/setgroups", "deny")) {

        std::cerr << "Failed to configure setgroups."
                  << std::endl;

        ProcessManager::terminateProcess(pid);
        close(pipe_fd[1]);
        ProcessManager::waitForProcess(pid, nullptr);

        return 1;
    }

    // Map namespace UID 0 to the current user's UID
    std::string uid_mapping =
        "0 " + std::to_string(getuid()) + " 1";

    if (!write_file(proc_path + "/uid_map", uid_mapping)) {

        std::cerr << "UID mapping failed." << std::endl;

        ProcessManager::terminateProcess(pid);
        close(pipe_fd[1]);
        ProcessManager::waitForProcess(pid, nullptr);

        return 1;
    }

    // Map namespace GID 0 to the current user's GID
    std::string gid_mapping =
        "0 " + std::to_string(getgid()) + " 1";

    if (!write_file(proc_path + "/gid_map", gid_mapping)) {

        std::cerr << "GID mapping failed." << std::endl;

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

    for (int i = 0; i < 25; i++) {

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

        if (!ProcessManager::terminateProcess(pid)) {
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

    // ==========================================
    // CGROUP STATISTICS
    // ==========================================

    std::cout << "\nSafeZone cgroup statistics:"
              << std::endl;

    std::cout << "Memory usage: ";

    std::system(("cat " + CGROUP_PATH +
                 "/memory.current").c_str());

    std::cout << "Process count: ";

    std::system(("cat " + CGROUP_PATH +
                 "/pids.current").c_str());

    std::cout << "\nSafeZone execution completed!"
              << std::endl;

    return 0;
}
