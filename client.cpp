#include <iostream>
#include <thread>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

int sock;

void receive_messages() {
    char buffer[1024];
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = recv(sock, buffer, sizeof(buffer), 0);
        if (bytes <= 0) {
            std::cout << "Disconnected from server.\n";
            break;
        }
        std::cout << buffer << std::flush;
    }
}

int main() {
    sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);
    connect(sock, (sockaddr*)&server_addr, sizeof(server_addr));

    std::cout << "Connected to server!\n";

    // Pehle receive thread start karo taaki "Enter username:" dikhe
    std::thread t(receive_messages);
    t.detach();

    // Thoda wait karo server ka prompt aane do
    usleep(100000); // 100ms

    // Send loop
    std::string message;
    while (std::getline(std::cin, message)) {
        message += "\n";
        send(sock, message.c_str(), message.size(), 0);
    }

    close(sock);
    return 0;
}
