#include <iostream>
#include <cstring>
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include "tools.h"
#include "Channel.h"
#include "EventLoop.h"
#include "Connection.h"

namespace inza {
Channel::Channel(inza::EventLoop* loop, int fd) : fd_(fd), loop_(loop) {
}

Channel::~Channel() {
}

int Channel::fd() { return fd_;}
//边缘触发模式
void Channel::useet() {
    events_ |= EPOLLET;
}   
//注册读事件
void Channel::enableReading() {
    events_ |= (EPOLLIN | EPOLLRDHUP);
    loop_->undate(this);
}    
// 注销读事件
void Channel::disableReading() {
    events_ &= ~EPOLLIN;
    loop_->undate(this);
}
// 注册写事件
void Channel::enableWriting() {
    events_ |= EPOLLOUT;
    loop_->undate(this);
}
// 注销写事件
void Channel::disableWriting() {
    events_ &= ~EPOLLOUT;      
    loop_->undate(this);
}
// 注销一切事件      
void Channel::disableAll() {
    events_ = 0;
    loop_->undate(this);
}
// 从epoll中删除  
void Channel::remove() {
    loop_->erase(this);
}                                                     

void Channel::setInEpoll() {
    inepoll_ = true;
}     

void Channel::setRevents(uint32_t ev) {
    revents_ = ev;
}        

bool Channel::inEpoll() {
    return inepoll_;
}        

uint32_t Channel::events() {
    return events_;
}

uint32_t Channel::revents() {
    return revents_;
}   

void Channel::setReadCallback(std::function<void()> func) {
    readcallback_ = func;
}

void Channel::setCloseCallBack(std::function<void()> func) {
    closecallback_ = func;
}

void Channel::setErrorCallBack(std::function<void()> func) {
    errorcallback_ = func;
}

void Channel::setWriteCallBack(std::function<void()> func) {
    writecallback_ = func;
}

void Channel::handleEvent() {
    if (revents_ & EPOLLRDHUP) {
        // std::cout << "Channel closecallback" << std::endl;
        if (closecallback_) closecallback_();
        return;
    }
    if (revents_ & (EPOLLERR | EPOLLHUP)) { 
        // std::cout << "Channel errorcallback" << std::endl;
        if (errorcallback_) errorcallback_(); 
        return;
    }
    if (revents_ & (EPOLLIN | EPOLLPRI)) {
        if (readcallback_) readcallback_();       
    }
    if (revents_ & EPOLLOUT) {
        if (writecallback_) 
            writecallback_();
        else 
            disableWriting();
    }
}

}
