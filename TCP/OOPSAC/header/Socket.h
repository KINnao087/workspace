#pragma once

#include <string>
#include <sys/socket.h>
#include <iostream>
#include <netinet/in.h>
#include "InetAddr.h"

namespace inza {
        //主要是一个帮助管理sock资源的类
        class Socket {
        private: 
            inza::InetAddr addr_;                   // 服务器就是监听端地址，否则就是对端地址
            int sockfd_;
            int protocol_;
            int type_;
            // bool valid_;                            // sockfd是否合法
            bool isblocking_;                       // 是否阻塞
        public:
            // 你需要传入IP， 端口，如果你申请了一个sockfd，那么可以传入它，让这个类来管理
            // explicit Socket(const std::string& ip, uint16_t port, int sockfd = -1,
            //                 int __domain = AF_INET, int __type = SOCK_STREAM, int __protocol = IPPROTO_TCP);
            // explicit Socket(const inza::info::InetAddr& addr, int sockfd = -1,
            //                 int __domain = AF_INET, int __type = SOCK_STREAM, int __protocol = IPPROTO_TCP);
            explicit Socket(int sockfd);
            ~Socket();
            Socket(const Socket&) = delete;
            Socket& operator=(const Socket&) = delete;

            //服务端使用
            bool bind(const inza::InetAddr& addr);
            //服务端使用
            bool listen();
            //服务端使用
            int accept(inza::InetAddr& clientaddr, socklen_t* len = nullptr, int type = 0);

            //客户端使用
            //表示发送连接请求，返回值表示是否成功发送连接请求，不代表已经建立连接
            bool connect(const inza::InetAddr& addr);
            //表示是否已经成功建立连接
            bool isConnect();

            //通用操作
            int __send(const std::string& data);
            //send之前 如果是非阻塞需要确保连接已经建立 while(isConnected());
            int send(const std::string& data);
            //通用操作
            int __send(const char* data, int len);
            //send之前 如果是非阻塞需要确保连接已经建立 while(isConnected());
            int send(const char* data, int len);
            //通用操作 接收数据
            int receive(char* buffer, size_t len);
            //通用操作 
            // sockaddr __getSockAddr() const;

            // bool isValid() const;
            // friend std::ostream& operator<<(std::ostream& os, const Socket& socket);
            
            bool close();
            
            bool setNonBlocking();
            bool setBlocking();
            bool isBlocking();
            
            //设置缓冲区大小
            bool setSendBufferSize(int bytes);
            bool setRecvBufferSize(int bytes);
            bool setSockAddr(sockaddr* addr);
            int  getSendBufferSize() const; // 返回实际内核生效值（字节），失败返回 -1 并设置 errno
            int  getRecvBufferSize() const; // 返回实际内核生效值（字节），失败返回 -1 并设置 errno
            const inza::InetAddr& addr() const;
            int fd() const;

            // 设置属性
            void setReuseAddr();
            void setNoDelay();
            void setReusePort();
            void setKeepAlive();
            void setAddr(const InetAddr& addr);
            
            // 日志打印
            friend std::ostream& operator<<(std::ostream& out, const inza::Socket& sock);
        };
}