#include "OOPSAC/OOPServer.h"
#include "Socket.h"
#include <iostream>

int main() {
    using namespace inza;
    server::Server server("192.168.15.132", 8080);
    if (!server.start()) {
        std::cerr << "Failed to start server." << std::endl;
        return -1;
    }

    std::cout << "Server is listening..." << std::endl;
    char buffer[1024];
    while (true) {
        int cfd = server.accept();
        inza::socket::Socket clientSocket(cfd);
        if (!clientSocket.isValid()) {
            std::cerr << "Failed to accept client connection." << std::endl;
            continue;
        }
        std::cout << "Client connected." << "\t" << clientSocket << std::endl;
        int len = clientSocket.receive(buffer, sizeof(buffer));
        if (len <= 0) {
            continue;
        } else {
            buffer[len] = 0;
            std::cout << "Received: " << buffer << std::endl;
            clientSocket.send("Message received");
        }
    }
}
