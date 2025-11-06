#pragma once
#include <functional>
#include "Socket.h"

namespace inza {
class EventLoop;
// Channel只负责管理fd，不负责关闭，关闭的工作交给Connection类
class Channel {
    // Socket* sock_;                                                    
    int fd_;                                                     // channel 和 epoll是一对一的关系   
    inza::EventLoop* loop_ = nullptr;                            // channel和epoll是多对一的关系，一个channel只会在一个epoll中
    bool inepoll_ = false;                                       // 代表是否已经在epoll中
    uint32_t events_ = 0;                                        // 需要监视的事件
    uint32_t revents_ = 0;                                       // 已经发生的事件
    std::function<void()> readcallback_;                         // 回调函数
    std::function<void()> closecallback_;                        // 回调函数 历经多次回调，然后交给Server删除sock和channel
    std::function<void()> errorcallback_;                        // 回调函数
    std::function<void()> writecallback_;
public: 
    Channel(inza::EventLoop* loop, int fd);
    ~Channel();

    int fd();                                                    // 返回fd
    void useet();                                                // 采用边缘触发
    bool isListen();                                             // 是否是监听端口
    void enableReading();                                        // 注册读事件
    void disableReading();                                       // 注销读事件
    void enableWriting();                                        // 注册写事件
    void disableWriting();                                       // 注销写事件
    // void enableWriting();   
    void disableAll();                                           // 注销一切事件
    void remove();                                               // 从epoll中删除        
    void setInEpoll();                                           // 将inepoll_设为true
    void setRevents(uint32_t ev);                               
    bool inEpoll();                                              // 是否在epoll中
    uint32_t events();
    uint32_t revents();    
    void setReadCallback(std::function<void()> func);            // 设置回调函数
    void setCloseCallBack(std::function<void()> func);
    void setErrorCallBack(std::function<void()> func);
    void setWriteCallBack(std::function<void()> func);
    void handleEvent();                                          // 处理事件              
    // void onMessage();
};
}
