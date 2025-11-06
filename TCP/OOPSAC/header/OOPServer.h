#pragma once
#include <string>
#include <functional>
#include <map>
#include <memory>
#include "Connection.h"
#include "EventLoop.h"
#include "Socket.h" 
#include "InetAddr.h"
#include "Accepter.h"
#include "ThreadPool.h"
namespace inza {

class Server {
    using spConnection = std::shared_ptr<Connection>;
    using upSocket = std::unique_ptr<Socket>;
    std::unique_ptr<EventLoop> mainloop_;                             // 主事件循环 主要用来处理accept请求
    std::vector<std::unique_ptr<EventLoop>> subloops_;                // 子事件循环 主要用来处理IO
    inza::ThreadPool* threadpool_;                           // 线程池
    int threadcnt_;                                         // 线程池大小（子事件循环个数）
    inza::Accepter* servaccepter_;                          // 一个server只会有一个Accepter
    std::map<int, spConnection> conns_;                // 一个server会有多个connection
    std::mutex connmutex_;

    std::function<void(spConnection)> newconnectioncb_;      // 新连接日志
    std::function<void(spConnection)> errorcb_;              // 连接错误日志
    std::function<void(spConnection)> closecb_;              // 连接关闭日志
    std::function<void(spConnection, std::shared_ptr<std::string>)> recvmessagecb_;            // 接收消息日志
    std::function<void(spConnection, std::shared_ptr<std::string>)> sendmessagecb_;            // 发送消息日志
    std::function<void(spConnection)> sendcomplatecb_;       // 发送回显消息日志
    std::function<void(EventLoop*)> timeoutcb_;            // epoll等待超时日志
    std::function<void(Accepter*)> startlisncb_;          // 监听端口日志

public:
    Server(const inza::InetAddr& addr, int threadsize);
    // Server(std::string ip, uint16_t port, int threadsize);
    ~Server();

    void start(); // 运行事件循环
    void stop();

    void newConnection(upSocket cliSock);
    void errorfd(spConnection connection);
    void closefd(spConnection connection);
    void sendMessage(spConnection conn, std::shared_ptr<std::string> str);
    void recvMessage(spConnection conn, std::shared_ptr<std::string> str);

    //  打印日志
    void sendComplateLog(spConnection conn);
    void epollTimeoutLog(EventLoop* loop);

    // eventloop相关
    void eraseConnection(int connfd);

    void setNewConnectioncb(std::function<void(spConnection)> func);
    void setErrorcb(std::function<void(spConnection)> func);
    void setClosecb(std::function<void(spConnection)> func);
    void setSendMessagecb(std::function<void(spConnection, std::shared_ptr<std::string>)> func);
    void setRecvMessagecb(std::function<void(spConnection, std::shared_ptr<std::string>)> func);
    void setSendComplatecb(std::function<void(spConnection)> func);
    void setTimeoutcb(std::function<void(EventLoop*)> func);
    void setStartLisncb(std::function<void(Accepter*)> func);

};


}
//已废弃
        // class Server {
        //     inza::socket::Socket listenSocket_;
        //     bool isinit_;
        // public:
        //     // 构造函数，初始化IP和端口，在什么地方监听
        //     // Server(const std::string& ip, int port = 8080
        //     //     , int __domain = AF_INET, int __type = SOCK_STREAM, int __protocol = IPPROTO_TCP);
        //     // Server(const inza::info::InetAddr& addr
        //     //     , int __domain = AF_INET, int __type = SOCK_STREAM, int __protocol = IPPROTO_TCP);
        //     Server(int sockfd);
        //     // 启动服务器
        //     bool start(const inza::info::InetAddr& addr);
        //     // 接受客户端连接
        //     int accept(sockaddr* clientaddr = nullptr, socklen_t* len = nullptr, int type = 0);
        //     // // 发送数据到客户端
        //     // bool send(const std::string& data);
        //     // // 接受客户端的数据
        //     // int getMessage(char buffer[], size_t len);
        //     // 获取当前客户端客户端sock
        //     int getListenSockfd() const;

        //     //是否已经bind & listen
        //     bool isInit() const;
            
        //     int setNonBlocking();
        //     int setBlocking();

        //         // 设置属性
        //     void setReuseAddr();
        //     void setNoDelay();
        //     void setReusePort();
        //     void setKeepAlive();
        // };
