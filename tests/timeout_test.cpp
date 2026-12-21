
#include <iostream>
#include <thread>
#include <chrono>

int main()
{
    std::cout << "Timeout Test Started" << std::endl;
    std::cout << "This workload will run for 40 seconds." << std::endl;

    std::this_thread::sleep_for(std::chrono::seconds(40));

    std::cout << "Timeout Test Completed Normally" << std::endl;

    return 0;
}
