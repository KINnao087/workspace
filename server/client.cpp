#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstring>
#include <string>
#include <arpa/inet.h>
#include <unistd.h>
#include "socket/socket.h"

int main() {
    using std::string;
    using inza::socket::Socket;
    string ip = "192.168.15.132";
    int port = 8080;
    Socket clientSocket(ip, port);
    clientSocket.connect();
    std::cout << "Connected to server at " << ip << ":" << port << std::endl;
    string data = "f**k you, server!";
    clientSocket.send(data);
    char buffer[1024];
    int len = clientSocket.receive(buffer, sizeof(buffer) - 1);
    if (len > 0) {
        std::cout << "Received from server: " << std::string(buffer, len) << std::endl;
    } else {
        std::cout << "Failed to receive data from server." << std::endl;
    }

    // int sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    // if (sockfd < 0) {
    //     std::cout << "create socket failed! errno: " << errno << std::endl
    //               << "errinfo: " << strerror(errno) << std::endl;
    //     exit(-1);
    // } else {
    //     std::cout << "create socket successful!" << std::endl;
    // }

    // string ip = "192.168.15.132";
    // int port = 8080;

    // sockaddr_in sockaddr;
    // memset(&sockaddr, 0, sizeof(sockaddr));
    // sockaddr.sin_family = AF_INET;  
    // sockaddr.sin_addr.s_addr = inet_addr(ip.c_str());
    // sockaddr.sin_port = htons(port);

    // if (connect(sockfd, (struct sockaddr*)&sockaddr, sizeof(sockaddr)) < 0) {
    //     std::cout << "connect failed! errno: " << errno << std::endl
    //               << "errinfo: " << strerror(errno) << std::endl;
    //     exit(-1);
    // } else {
    //     std::cout << "connect successful!" << std::endl;
    // }

    // //发送数据
    // string data = "Hello, server!";
    // send(sockfd, data.c_str(), data.size(), 0);

    // //接受来自服务器的数据
    // char buffer[1024];
    // size_t len = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    // buffer[len] = '\0';
    // std::cout << "Received from server: " << buffer << std::endl;
    return 0;
}