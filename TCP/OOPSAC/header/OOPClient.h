#pragma once
#include <netinet/in.h> 
#include <string>
#include "Socket.h" 
#include "InetAddr.h"

namespace inza {
    class Client {
        inza::Socket clientSocket_;
        bool isinit_;
        bool isConnect_;
    public:
        // // 连接到的服务器的ip和端口
        // Client(const std::string& ip, int port = 8080,
        //         int __domain = AF_INET, int __type = SOCK_STREAM, int __protocol = IPPROTO_TCP);
        Client(int sockfd);
        // 启动客户端，连接到服务器
        bool connect(const inza::InetAddr& addr);
        // 发送数据到服务器
        bool send(const std::string& data);
        bool send(const char* data, int size);
        // 接收服务器的数据
        int receive(char buffer[], size_t len);
        // 获取客户端的socket地址信息
        // sockaddr_in getSockAddr() const;
        int fd() const;

        //是否已经初始化了
        bool isInit() const;

        int setNonBlocking();
        int setBlocking();
    };
}