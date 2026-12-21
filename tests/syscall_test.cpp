#include <sched.h>
#include <cstdio>
#include <iostream>

int main() {
    if (unshare(CLONE_NEWUSER) == 0)
        std::cout << "unshare allowed (not protected)" << std::endl;
    else
        std::perror("unshare blocked");
}