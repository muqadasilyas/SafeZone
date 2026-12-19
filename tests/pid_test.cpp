#include <iostream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>
#include <cerrno>
#include <cstring>

int main() {

    std::vector<pid_t> children;

    std::cout << "SafeZone PID Test Started"
              << std::endl;

    for (int i = 1; i <= 20; i++) {

        pid_t pid = fork();

        if (pid == -1) {

            std::cerr << "Process creation failed at attempt "
                      << i << ": "
                      << strerror(errno)
                      << std::endl;

            break;
        }

        if (pid == 0) {

            // Keep child alive temporarily
            sleep(15);
            _exit(0);
        }

        children.push_back(pid);

        std::cout << "Created child process: "
                  << pid << std::endl;
    }

    // Wait for all successfully created children
    for (pid_t child : children) {
        waitpid(child, nullptr, 0);
    }

    std::cout << "PID Test Completed"
              << std::endl;

    return 0;
}
