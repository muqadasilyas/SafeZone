#include <iostream>
#include <vector>
#include <cstring>
#include <unistd.h>

int main() {

    const size_t MB = 1024 * 1024;
    const size_t ALLOCATION_MB = 16;

    std::vector<char*> blocks;

    std::cout << "SafeZone Memory Test Started"
              << std::endl;

    while (true) {

        char* block = new char[ALLOCATION_MB * MB];

        // Touch every 4 KB page
        for (size_t i = 0; i < ALLOCATION_MB * MB; i += 4096) {
            block[i] = 1;
        }

        blocks.push_back(block);

        std::cout << "Allocated: "
                  << blocks.size() * ALLOCATION_MB
                  << " MB" << std::endl;

        sleep(1);
    }

    return 0;
}
