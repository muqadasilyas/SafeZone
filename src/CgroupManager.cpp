
#include "CgroupManager.h"
#include <sys/stat.h>
#include <cerrno>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <fstream>
// SafeZone cgroup location
static const std::string UID = std::to_string(getuid());

static const std::string CGROUP_PATH =
    "/sys/fs/cgroup/user.slice/user-" + UID + ".slice/"
    "user@" + UID + ".service/safezone";
// Internal helper: write to a cgroup control file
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

// Place a process inside the SafeZone cgroup
bool CgroupManager::addProcess(pid_t pid) {

    std::string cgroupFile = CGROUP_PATH + "/cgroup.procs";
    std::string processId = std::to_string(pid);

    return writeFile(cgroupFile, processId);
}

// Configure CPU, memory and process limits
bool CgroupManager::configureLimits(long memoryMB, int maxProcesses, int cpuPercent) {
    rmdir(CGROUP_PATH.c_str());
     if (mkdir(CGROUP_PATH.c_str(), 0755) == -1 && errno != EEXIST) {
    perror("Creating cgroup failed");
    return false;
}
    // CPU limit: 50%
    if (!writeFile(CGROUP_PATH + "/cpu.max",
                   std::to_string(cpuPercent * 1000) + " 100000")) {
        return false;
    }

    // Memory limit: 256 MiB
    if (!writeFile(CGROUP_PATH + "/memory.max",
                   std::to_string(memoryMB * 1024 * 1024))) {
        return false;
    }

    // Maximum number of processes: 10
    if (!writeFile(CGROUP_PATH + "/pids.max",
                   std::to_string(maxProcesses))) {
        return false;
    }

    // Disable swap usage
    if (!writeFile(CGROUP_PATH + "/memory.swap.max",
                   "0")) {
        return false;
    }

    return true;
}

// Read current memory usage
std::string CgroupManager::getMemoryUsage() {

    std::string path = CGROUP_PATH + "/memory.current";

    FILE* file = fopen(path.c_str(), "r");

    if (file == nullptr) {
        perror("Reading memory.current failed");
        return "Unavailable";
    }

    char buffer[64];

    if (fgets(buffer, sizeof(buffer), file) == nullptr) {
        fclose(file);
        return "Unavailable";
    }

    fclose(file);

    return buffer;
}

// Read current process count
std::string CgroupManager::getProcessCount() {

    std::string path = CGROUP_PATH + "/pids.current";

    FILE* file = fopen(path.c_str(), "r");

    if (file == nullptr) {
        perror("Reading pids.current failed");
        return "Unavailable";
    }

    char buffer[64];

    if (fgets(buffer, sizeof(buffer), file) == nullptr) {
        fclose(file);
        return "Unavailable";
    }

    fclose(file);
    return buffer;
}
bool CgroupManager::killAll() {
    return writeFile(CGROUP_PATH + "/cgroup.kill", "1");
}

long CgroupManager::readValue(const std::string& file, const std::string& key) {
    std::ifstream in(CGROUP_PATH + "/" + file);
    std::string name;
    long value = -1;
    if (key.empty()) {
        in >> value;
        return value;
    }
    while (in >> name >> value) {
        if (name == key) return value;
    }
    return -1;
}