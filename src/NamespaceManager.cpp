
#include "NamespaceManager.h"

#include <sched.h>
#include <sys/mount.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>

// Internal helper: write to a Linux control file
static bool writeFile(const std::string& path,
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

// Create the user namespace
bool NamespaceManager::createUserNamespace() {

    return unshare(CLONE_NEWUSER) == 0;
}

// Configure UID and GID mappings
bool NamespaceManager::configureUidGidMappings(pid_t pid) {

    std::string procPath = "/proc/" + std::to_string(pid);

    // Disable setgroups before writing gid_map
    if (!writeFile(procPath + "/setgroups", "deny")) {
        return false;
    }

    // Map namespace UID 0 to current user's UID
    std::string uidMapping =
        "0 " + std::to_string(getuid()) + " 1";

    if (!writeFile(procPath + "/uid_map", uidMapping)) {
        return false;
    }

    // Map namespace GID 0 to current user's GID
    std::string gidMapping =
        "0 " + std::to_string(getgid()) + " 1";

    if (!writeFile(procPath + "/gid_map", gidMapping)) {
        return false;
    }

    return true;
}

// Create additional namespaces
bool NamespaceManager::createAdditionalNamespaces() {

    if (unshare(CLONE_NEWUTS |
                CLONE_NEWNET |
                CLONE_NEWNS |
                CLONE_NEWPID) == -1) {
        return false;
    }

    // Set isolated hostname
    if (sethostname("SafeZone", 8) == -1) {
        return false;
    }

    // Make mount propagation private
    if (mount(nullptr, "/", nullptr,
              MS_REC | MS_PRIVATE, nullptr) == -1) {
        return false;
    }

    return true;
}

// Mount a fresh /proc filesystem
bool NamespaceManager::mountProc() {

    return mount("proc", "/proc", "proc", 0, nullptr) == 0;
}
