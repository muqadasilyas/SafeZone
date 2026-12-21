#include <fstream>
#include <iostream>

int main() {
    std::ofstream file("safezone_proof.txt");
    if (file) std::cout << "Write succeeded (not protected)" << std::endl;
    else std::cout << "Write blocked" << std::endl;
}