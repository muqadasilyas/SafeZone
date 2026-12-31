
#ifndef CGROUP_MANAGER_H
#define CGROUP_MANAGER_H

#include <sys/types.h>
#include <string>

class CgroupManager {

public:
    static long readValue(const std::string& file, const std::string& key = "");
    static bool killAll();
    // Place a process inside the SafeZone cgroup
    static bool addProcess(pid_t pid);

    // Configure CPU, memory and process limits
   static bool configureLimits(long memoryMB = 256, int maxProcesses = 10, int cpuPercent = 50);
    // Read current memory usage
    static std::string getMemoryUsage();

    // Read current process count
    static std::string getProcessCount();

};

#endif
