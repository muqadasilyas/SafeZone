#include "ProcessManager.h"
#include <seccomp.h>
#include <sched.h>
#include <cerrno>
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
void ProcessManager::executeProgram(const char* path, int fd) {
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ALLOW);
    if (!ctx) _exit(126);

    const int blocked[] = {
        SCMP_SYS(mount), SCMP_SYS(umount2), SCMP_SYS(unshare),
        SCMP_SYS(setns), SCMP_SYS(ptrace), SCMP_SYS(reboot),
        SCMP_SYS(kexec_load), SCMP_SYS(init_module),
        SCMP_SYS(finit_module), SCMP_SYS(delete_module),
        // Newer mount APIs, which would otherwise bypass the mount block
        SCMP_SYS(mount_setattr), SCMP_SYS(move_mount), SCMP_SYS(open_tree),
        SCMP_SYS(fsopen), SCMP_SYS(fsconfig), SCMP_SYS(fsmount),
        SCMP_SYS(fspick), SCMP_SYS(pivot_root), SCMP_SYS(kexec_file_load)
    };
    for (int call : blocked)
        if (seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EPERM), call, 0) != 0) _exit(126);

    // Block new user namespaces through clone; clone3 falls back to clone
    if (seccomp_rule_add(ctx, SCMP_ACT_ERRNO(EPERM), SCMP_SYS(clone), 1,
            SCMP_A0(SCMP_CMP_MASKED_EQ, CLONE_NEWUSER, CLONE_NEWUSER)) != 0 ||
        seccomp_rule_add(ctx, SCMP_ACT_ERRNO(ENOSYS), SCMP_SYS(clone3), 0) != 0)
        _exit(126);

    if (seccomp_load(ctx) != 0) _exit(126);
    seccomp_release(ctx);
    char* const args[] = {const_cast<char*>(path), nullptr};
    fexecve(fd, args, environ);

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