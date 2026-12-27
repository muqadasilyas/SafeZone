#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>

int main() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(53);
    inet_pton(AF_INET, "8.8.8.8", &addr.sin_addr);
    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0)
        puts("Network reachable");
    else
        perror("Network blocked");
    close(s);
}
