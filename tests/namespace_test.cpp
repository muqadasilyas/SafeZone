
#include <iostream>
#include <sched.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <cstdio>
#include <string>
#include <sys/mount.h>
#include <sys/wait.h>
#include <cstdlib>

bool write_file(const std::string& path, const std::string& value) {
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
    uid_t original_uid = getuid();
    gid_t original_gid = getgid();

    std::cout << "Original PID: " << getpid() << std::endl;

    // Step 1: Create user and UTS namespaces
    if (unshare(CLONE_NEWUSER | CLONE_NEWUTS | CLONE_NEWNET) == -1) {
        perror("User/UTS namespace creation failed");
        return 1;
    }

    // Step 2: Configure UID mapping
    if (!write_file("/proc/self/uid_map",
                    "0 " + std::to_string(original_uid) + " 1")) {
        return 1;
    }

    // Step 3: Configure GID mapping
    if (!write_file("/proc/self/setgroups", "deny")) {
        return 1;
    }

    if (!write_file("/proc/self/gid_map",
                    "0 " + std::to_string(original_gid) + " 1")) {
        return 1;
    }

    // Step 4: Configure UTS namespace
    if (sethostname("SafeZone", 8) == -1) {
        perror("sethostname failed");
        return 1;
    }
    // Step 5: Display isolated network interfaces
std::cout << "\nNetwork namespace ID:" << std::endl;
system("readlink /proc/self/ns/net");

std::cout << "\nNetwork interfaces inside SafeZone:" << std::endl;
system("ip link");

// Step 6: Create mount and PID namespaces
if (unshare(CLONE_NEWNS | CLONE_NEWPID) == -1) {
    perror("Mount/PID namespace creation failed");
    return 1;
}

    // Make mount changes private
    if (mount(nullptr, "/", nullptr, MS_REC | MS_PRIVATE, nullptr) == -1) {
        perror("Making mounts private failed");
        return 1;
    }

    // Step 6: Fork to enter the new PID namespace
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork failed");
        return 1;
    }

    if (pid == 0) {
        // This process becomes PID 1 in the new namespace
        std::cout << "\nInside SafeZone namespace" << std::endl;
        std::cout << "Namespace PID: " << getpid() << std::endl;

        // Step 7: Mount a fresh /proc
        if (mount("proc", "/proc", "proc", 0, nullptr) == -1) {
            perror("Mounting proc failed");
            _exit(1);
        }

        // Create another process inside the namespace
        pid_t child = fork();

        if (child == -1) {
            perror("Inner fork failed");
            _exit(1);
        }

        if (child == 0) {
            std::cout << "Child process PID: " << getpid() << std::endl;
            sleep(5);
            _exit(0);
        }

        // Display processes visible inside the namespace
        std::cout << "\nProcesses visible inside SafeZone:" << std::endl;
        system("ps -ef");

        waitpid(child, nullptr, 0);
        std::cout << "\nNamespace test completed." << std::endl;

        _exit(0);
    }

    // Original parent waits outside the PID namespace
    int status = 0;
    waitpid(pid, &status, 0);

    std::cout << "\nOutside namespace:" << std::endl;
    std::cout << "Original parent PID: " << getpid() << std::endl;
    std::cout << "Namespace process PID as seen by parent: "
              << pid << std::endl;

    return 0;
}
