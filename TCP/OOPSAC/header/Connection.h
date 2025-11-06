#pragma once
#include <memory>
#include <atomic>
#include "Timestamp.h"
#include "EventLoop.h"
#include "Socket.h"
#include "Channel.h"
#include "Buffer.h"

namespace inza {
// 处理服务端和客户端连接内容 是Channel的上层类 封装了Channel的部分功能 用来管理Socket的生命周期
class Connection : public std::enable_shared_from_this<Connection> { 
    using spConnection = std::shared_ptr<Connection>;
    using upSocket = std::unique_ptr<Socket>;
    inza::EventLoop* loop_;                 // 这个loop并不属于Connection
    upSocket clisocket_;                    // clientSocket由Accepter赋予并交由Connection管理生命周期  使用unique_ptr的意义在于强调“独属”,并且方便内存管理  
    std::unique_ptr<Channel> clichannel_;             // 这个也同样属于Connection  clisocket要保证先于clichannel构造 因此 clisocket要写在clichannel之前
    inza::Buffer inputbuffer_;              // 接收缓冲区
    inza::Buffer outputbuffer_;             // 发送缓冲区
    std::atomic_bool isconnect_;            // 是否时连接状态
    
    std::function<void(spConnection)> closecallback_;   // 关闭的回调函数，回调Server类中的closefd
    std::function<void(spConnection)> errorcallback_;   // 发生错误时调用的回调函数
    std::function<void(spConnection, std::shared_ptr<std::string>)> recvcallback_;    // 接收消息  Server::recvMessage
    std::function<void(spConnection, std::shared_ptr<std::string>)> sendcallback_;    // 发送回显时调用的回调函数   Server::sendMessage
    std::function<void(spConnection)> sendcomplatecallback_;            // 回显消息发送完毕

    Timestamp lasttime_;                    // 创建，接收报文时更新时间戳
public:
    Connection(inza::EventLoop* loop, upSocket clientSocket);
    ~Connection();

    int fd();
    void closefd();
    void errorfd();
    void setCloseCallBack(std::function<void(spConnection)> closecallback);
    void setErrorCallBack(std::function<void(spConnection)> errorcallback);
    void setRecvCallBack(std::function<void(spConnection, std::shared_ptr<std::string>)> func);
    void setSendCallBack(std::function<void(spConnection, std::shared_ptr<std::string>)> sendcallback);
    void setSendComplatedCallBack(std::function<void(spConnection)> comlatedcallback);
    void onMessage();                                       // 处理读事件
    void send(std::shared_ptr<std::string> str);                 // 把需要发送的数据保存到outputbuffer_;  不管在IO线程还是工作线程都发送
    void sendInIO(std::shared_ptr<std::string> str);             // 在IO线程中才发送数据，否则将此函数交给IO线程
    void writeCallBack();
    void enableReading();
    const Socket* clientSocket() const;    
    const Timestamp& getLastTime() const; 
    bool timeout(int t);                                            // 判断当前连接是否超时

    EventLoop* loop();
};
}