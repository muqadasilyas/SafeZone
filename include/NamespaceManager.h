
#ifndef NAMESPACE_MANAGER_H
#define NAMESPACE_MANAGER_H

#include <sys/types.h>
#include <string>

class NamespaceManager {

public:

    // Create the user namespace
    static bool createUserNamespace();

    // Configure UID and GID mappings
    static bool configureUidGidMappings(pid_t pid);

    // Create UTS, network, mount and PID namespaces
    static bool createAdditionalNamespaces();

    // Mount a fresh /proc filesystem
    static bool mountProc();

};

#endif
