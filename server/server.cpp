#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cstring>
#include <string>
#include <arpa/inet.h>
#include <unistd.h>
#include "socket/Socket.h"

int main() {
    using std::string;
    using inza::socket::Socket;
    
    string ip = "192.168.15.132";
    int port = 8080;
    Socket serverSocket(ip, port);
    serverSocket.bind();
    serverSocket.listen();
    std::cout << "Server is listening on " << ip << ":" << port << std::endl;
    char buffer[1024];
    while (true) {
        Socket clientSocket = serverSocket.accept();
        int len = clientSocket.receive(buffer, sizeof(buffer) - 1);
        if (len > 0) {
            buffer[len] = '\0'; // 确保字符串以null结尾
            std::cout << "Received from client: " << buffer << std::endl;
            string response = "Hello, client!";
            clientSocket.send(response);
        } else {
            std::cout << "Failed to receive data from client." << std::endl;
        }
    }
    
    // //创建套接字
    // int sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    // if (sockfd < 0) {
    //     // printf("创建socket失败！错误代码是：%d\n %s", errno, strerror(errno));
    //     std::cout << "create socket failed! errno: " << errno << std::endl
    //                 << "errinfo: " << strerror(errno) << std::endl;
    //     exit(-1);
    // } else {
    //     std::cout << "create socket successful!" << std::endl;
    // }

    // //套接字需要绑定的ip和端口
    // std::string ip = "192.168.15.132";
    // int port = 8080;

    // //转换地址
    // sockaddr_in sockaddr;
    // memset(&sockaddr, 0, sizeof(sockaddr));
    // sockaddr.sin_family = AF_INET;
    // sockaddr.sin_addr.s_addr = inet_addr(ip.c_str());
    // sockaddr.sin_port = htons(port);

    // //绑定套接字
    // int ok = bind(sockfd, (struct sockaddr*)&sockaddr, sizeof(sockaddr_in));
    // if (ok == 0) {
    //     std::cout << "bind successful!" << std::endl;
    // } else {
    //     std::cout << "bind failed! errno: " << errno << std::endl
    //                 << "errinfo: " << strerror(errno) << std::endl;
    //     exit(-1);
    // }

    // //套接字监听，这里的套接字并不是用来传输数据的，而是用来检查到来的请求的。
    // if (listen(sockfd, port) < 0) {
    //     std::cout << "listen failed! errno: " << errno << std::endl
    //         << "errinfo: " << strerror(errno) << std::endl;
    //     exit(-1);
    // }
    // std::cout << "sock start listening..." << std::endl;

    // const std::string data = "Hello, client!";
    // while (true) {
    //     //这才是用来发送消息的套接字
    //     int nsockfd = accept(sockfd, nullptr, nullptr);
    //     if (nsockfd < 0) {
    //         std::cout << "accept failed! errno: " << errno << std::endl
    //                     << "errinfo: " << strerror(errno) << std::endl;
    //         exit(-1);
    //     }

    //     char buffer[1024];
    //     size_t len = recv(nsockfd, buffer, sizeof(buffer), 0);
    //     buffer[len] = '\0'; // 确保字符串以null结尾
    //     std::cout << "Received from client: " << buffer << std::endl;    
    //     send(nsockfd, data.c_str(), data.size(), 0);
    //     sleep(1);
    // }

    // close(sockfd);
    return 0;
}