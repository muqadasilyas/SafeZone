
#include <iostream>
#include <chrono>
#include <cstdint>

int main()
{
    std::cout << "CPU Test Started" << std::endl;
    std::cout << "Running CPU-intensive workload for 12 seconds."
              << std::endl;
    std::cout << "CPU limit is set by SafeZone." << std::endl;

    const auto start = std::chrono::steady_clock::now();
    const auto duration = std::chrono::seconds(12);

    volatile std::uint64_t counter = 0;

    while (std::chrono::steady_clock::now() - start < duration) {
        ++counter;
    }

    std::cout << "CPU Test Completed." << std::endl;
    std::cout << "Total iterations: " << counter << std::endl;

    return 0;
}
