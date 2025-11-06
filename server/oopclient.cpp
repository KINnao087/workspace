#include <iostream>
#include "OOPSAC/OOPClient.h"

using namespace inza::client;
int main() {
    Client client("192.168.15.132", 8080);
    if (!client.connect()) {
        std::cerr << "Failed to connect to server." << std::endl;
        return -1;
    }
    std::cout << "Connected to server." << std::endl;
    std::string data;
    std::cout << "Enter data to send to server: ";
    std::getline(std::cin, data);
    if (client.send(data)) {
        std::cout << "Data sent to server: " << data << std::endl;
    } else {
        std::cerr << "Failed to send data to server." << std::endl;
        exit(-1);
    }
}