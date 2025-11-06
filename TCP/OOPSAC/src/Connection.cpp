#include <iostream>
#include <cstring>
#include <unistd.h>      // read, write, close
#include <sys/time.h>    // struct timeval
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include "Connection.h"

namespace inza {
//这边设置参数为unique_ptr能强调语义
Connection::Connection(EventLoop* loop, upSocket clientSocket) : loop_(loop), clisocket_(std::move(clientSocket)), clichannel_(new Channel(loop_, clisocket_->fd())) {
    // clichannel_ = new Channel(loop_, clisocket_.get()); // 这边我们通过多次回调获得了从Accepter传过来的Socket，我们还需要创建一个新的Channel来管理这个Socket
    // clichannel_->useet();
    clichannel_->setReadCallback(std::bind(&inza::Connection::onMessage, this));
    clichannel_->setCloseCallBack(std::bind(&inza::Connection::closefd, this));
    clichannel_->setErrorCallBack(std::bind(&inza::Connection::errorfd, this));
    clichannel_->setWriteCallBack(std::bind(&inza::Connection::writeCallBack, this));
    // clichannel_->enableReading(); // 这里就开始读会有问题
    isconnect_ = true;
}

Connection::~Connection() {
    // delete clichannel_;
    // delete clisocket_;
    // std::cout << "连接断开" << std::endl;
}

void Connection::closefd() {
    isconnect_ = false;
    // clichannel_->remove();
    closecallback_(shared_from_this());
}

void Connection::errorfd() {
    isconnect_ = false;
    // clichannel_->remove();
    errorcallback_(shared_from_this());
}

int Connection::fd() {
    return clisocket_->fd();
}

// 处理读事件
void Connection::onMessage() {
    char buffer[1024];
    auto& clientSock = clisocket_;
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int rdlen = 0;
        rdlen = clientSock->receive(buffer, sizeof(buffer));
        if (rdlen > 0)
        { // 成功接收数据

            inputbuffer_.append(buffer, rdlen);
            Frame ret;
            // std::cout << 1 << std::endl;
            while (true) {
                auto str = std::make_shared<std::string>();
                if (!inputbuffer_.peekFrame(*str)) {break;}
                // std::cout << 3 << std::endl;
                // std::cout << "connection::onmessage " << *str << std::endl;
                recvcallback_(shared_from_this(), str);
                sendcallback_(shared_from_this(), str);
                inputbuffer_.popFrame();
                // str->clear();
                // sleep(1);
            }
        }
        else if (rdlen == -1 && errno == EINTR)
        { // 读取过程中信号中断
            continue;
        }
        else if (rdlen == -1 && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) // 读取完毕
        {
            break;
        } 
        else if (rdlen == 0) // 客户端连接断开
        {
            clichannel_->remove();
            closecallback_(shared_from_this());
            break;
        }
    }
}

void Connection::setCloseCallBack(std::function<void(spConnection)> closecallback) {
    closecallback_ = closecallback;
}
void Connection::setErrorCallBack(std::function<void(spConnection)> errorcallback) {
    errorcallback_ = errorcallback;
}
void Connection::setRecvCallBack(std::function<void(spConnection, std::shared_ptr<std::string>)> func) {
    recvcallback_ = func;
}

void Connection::setSendCallBack(std::function<void(spConnection, std::shared_ptr<std::string>)> sendcallback) {
    sendcallback_ = sendcallback;
}
void Connection::setSendComplatedCallBack(std::function<void(spConnection)> comlatedcallback) {
    sendcomplatecallback_ = comlatedcallback;
}
// 把需要发送的数据保存到outputbuffer_,不管在IO线程还是工作线程都发送, 请不要将数据长度包含在内 
void Connection::send(std::shared_ptr<std::string> str) {
    if (isconnect_ == false) return;
    // std::cout << "Connection::send  str: " << (*str) << std::endl;
    if (loop_ -> isInThread()) { // 判断当前线程是否是IO线程
        // 如果当前线程是IO线程
        // std::cout << "Connection::send() current thread type: IO" << std::endl;
        sendInIO(str);
    } else {
        // 如果当前线程不是IO线程，将发送的数据交给IO线程处理
        // std::cout << "Connection::send() current thread type: WORK" << std::endl;
        loop_->pushTaskInQueue(std::bind(&Connection::sendInIO, this, str));
        // 在将任务放入loop的准备队列后，就会唤醒loop中wakeupfd，进而唤醒epoll对于wakeupfd的监听，这就达到了将send任务交给IO线程处理的效果
    }

}
// 在IO线程中才发送数据，否则将此函数交给IO线程
void Connection::sendInIO(std::shared_ptr<std::string> str) {
    // printf("Connection::sendInIO()  current thread is: %ld", syscall(SYS_gettid));
    outputbuffer_.frameAppend(str->data(), str->size());
    clichannel_->enableWriting();
}            

// 供channel使用的回调函数
void Connection::writeCallBack() {
    int wtlen = clisocket_->send(outputbuffer_.data(), outputbuffer_.size());
    // std::cout << "wtlen: " << wtlen << std::endl;
    if (wtlen > 0) outputbuffer_.eraseFront(wtlen);
    if (outputbuffer_.size() == 0) clichannel_->disableWriting(), sendcomplatecallback_(shared_from_this());
}
const Socket* Connection::clientSocket() const {
    return clisocket_.get();
}    

void Connection::enableReading() {
    clichannel_->enableReading();
}

const Timestamp& Connection::getLastTime() const {
    return lasttime_;
}

// 判断当前连接是否超时
bool Connection::timeout(int t) {
    Timestamp curtime;
    return curtime - lasttime_ >= t;
}

EventLoop* Connection::loop() {
    return loop_;
}


}
