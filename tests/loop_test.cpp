#include <iostream>

int main() {
    std::cout << "SafeZone Loop Test Started" << std::endl;
    volatile unsigned long x = 0;
    while (true) x = x + 1;
}