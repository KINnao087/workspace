#pragma once
#include <memory>
#include <string>
#include "EventLoop.h"
#include "Socket.h"
#include "Channel.h"

namespace inza {
class Accepter { // 处理客户端连接请求 是Channel的上层类 封装了Channel的部分功能
    using upSocket = std::unique_ptr<Socket>;
    EventLoop* loop_;                                   // 不属于这个类
    Socket lisnsock_;                                   // 属于这个类  在构造器中创建
    Channel lisnchannel_;                               // 属于这个类  这边将lisnsock 和 lisnchannel放入栈内存方便管理 在构造器中创建
    std::function<void(upSocket)> newConnectioncb_;
    // std::function<void(Accepter*)> lisnLogcb_;
public:  
    Accepter(EventLoop* loop, std::string ip, uint16_t port);
    ~Accepter();

    void newConnect();
    void setNewConnectionCb(std::function<void(upSocket)> func);
    // void setLisnLogcb(std::function<void(Accepter*)> func);
    int fd();
    void enableReading();
};
}