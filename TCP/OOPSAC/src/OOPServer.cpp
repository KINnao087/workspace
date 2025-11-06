#include <iostream>
#include "OOPServer.h"
#include "Accepter.h"
#include "Connection.h"
namespace inza {


Server::Server(const inza::InetAddr& addr, int threadsize) : threadcnt_(threadsize), mainloop_(new EventLoop(true)) {
    mainloop_->setTimeoutCallback(std::bind(&Server::epollTimeoutLog, this, std::placeholders::_1));
    mainloop_->setConnectionTimeoutCallback(std::bind(&Server::eraseConnection, this, std::placeholders::_1));

    servaccepter_ = new Accepter(mainloop_.get(), addr.ip(), addr.port());
    servaccepter_->setNewConnectionCb(std::bind(&Server::newConnection, this, std::placeholders::_1));
    servaccepter_->enableReading();
    
    threadpool_ = new ThreadPool(threadcnt_, ThreadType::IO);
    for (int i = 0; i < threadcnt_; i++) {
        subloops_.emplace_back(new EventLoop(false));
        subloops_[i]->setTimeoutCallback(std::bind(&Server::epollTimeoutLog, this, std::placeholders::_1));
        subloops_[i]->setConnectionTimeoutCallback(std::bind(&Server::eraseConnection, this, std::placeholders::_1));
        threadpool_->pushTask(std::bind(&EventLoop::run, subloops_[i].get()));
    }
}

Server::~Server() {
    // for (auto& e : conns_) { //使用智能指针就不需要手动释放
    //     delete e.second;
    // }
    // for (int i = 0; i < subloops_.size(); i++) delete subloops_[i];
    delete servaccepter_;
    delete threadpool_;
}

void Server::start() {
    mainloop_->run();
}
void Server::stop() {
    mainloop_->stop(); // 停止主事件循环
    std::cout << "停止主事件循环" << std::endl;
    for (auto& e : subloops_) e->stop(); // 停止从事件循环
    std::cout << "停止从事件循环" << std::endl;
    threadpool_->stop(); // 停止IO线程
    std::cout << "停止IO线程" << std::endl;
}


// 有锁 /////////////////////
void Server::newConnection(upSocket cliSock) {
    int fd = cliSock->fd();
    // inza::Connection* clientConnection = new inza::Connection(mainloop_, cliSock);
    inza::Connection* __clientConnection = new inza::Connection(subloops_[fd % threadcnt_].get(), std::move(cliSock));
    std::shared_ptr<Connection> clientConnection(__clientConnection);
    clientConnection->setCloseCallBack(std::bind(&Server::closefd, this, std::placeholders::_1)); // 这边要用std::placeholders来填而不能直接传入sharedptr，会造成强引用环
    clientConnection->setErrorCallBack(std::bind(&Server::errorfd, this, std::placeholders::_1));
    clientConnection->setSendCallBack(std::bind(&Server::sendMessage, this, std::placeholders::_1, std::placeholders::_2));
    clientConnection->setRecvCallBack(std::bind(&Server::recvMessage, this, std::placeholders::_1, std::placeholders::_2));
    clientConnection->setSendComplatedCallBack(std::bind(&Server::sendComplateLog, this, std::placeholders::_1));
    // 注意，如果两个线程同时向容器中添加元素，会有危险，这里要加锁   
    { // tcpserver中的map存放了所有线程中的connection，这里增加和删除都是需要加锁的
        std::lock_guard<std::mutex> lg(connmutex_);
        conns_[fd] = clientConnection;
    }

    subloops_[fd % threadcnt_]->addConnection(clientConnection);
    if (newconnectioncb_) newconnectioncb_(clientConnection);
    clientConnection->enableReading();
}


void Server::closefd(spConnection connection) {
    if (closecb_) closecb_(connection);
    connection->loop()->eraseConnection(connection);
    {
        std::lock_guard<std::mutex> lg(connmutex_);
        conns_.erase(connection->fd());
    }
}

void Server::errorfd(spConnection connection) {
    if (errorcb_) errorcb_(connection);
    std::lock_guard<std::mutex> lg(connmutex_);
    conns_.erase(connection->fd());
}

// 这里的信息不要带有长度
void Server::sendMessage(spConnection conn, std::shared_ptr<std::string> str) {
    if (sendmessagecb_) sendmessagecb_(conn, str); // 回调EchoServer的handleRecvMessage()然后再调用conn->send()
    // conn->send(s, len);
}
void Server::recvMessage(spConnection conn, std::shared_ptr<std::string> str) {
    if (recvmessagecb_) recvmessagecb_(conn, str);
}

// 打印发送回显消息完成
void Server::sendComplateLog(spConnection conn) {
    if (sendcomplatecb_) sendcomplatecb_(conn);    
}
//打印epoll等待超时
void Server::epollTimeoutLog(EventLoop* loop) {
    if (timeoutcb_) timeoutcb_(loop);
}
// 打印服务器监听sock
// void Server::lisnSockLog(Accepter* accept) {
//     if (startlisncb_) startlisncb_(accept);
// }
void Server::eraseConnection(int connfd) {
    std::lock_guard<std::mutex> lg(connmutex_);
    // std::cout << "Server::eraseConnection start" << std::endl;
    conns_.erase(connfd);
    // std::cout << "Server::eraseConnection ok" << std::endl;
}


// 新连接日志
void Server::setNewConnectioncb(std::function<void(spConnection)> func) {
    newconnectioncb_ = func;
}
// 连接错误日志
void Server::setErrorcb(std::function<void(spConnection)> func) {
    errorcb_ = func;
}
// 连接关闭日志
void Server::setClosecb(std::function<void(spConnection)> func) {
    closecb_ = func;
}
// 接收消息日志
void Server::setSendMessagecb(std::function<void(spConnection, std::shared_ptr<std::string>)> func) {
    sendmessagecb_ = func;
}
// 发送会先消息日志
void Server::setSendComplatecb(std::function<void(spConnection)> func) {
    sendcomplatecb_ = func;
}
void Server::setRecvMessagecb(std::function<void(spConnection, std::shared_ptr<std::string>)> func) {
    recvmessagecb_ = func;
}
// epoll等待超时日志
void Server::setTimeoutcb(std::function<void(EventLoop*)> func) {
    timeoutcb_ = func;
}
// 监听端口日志
void Server::setStartLisncb(std::function<void(Accepter*)> func) {
    startlisncb_ = func;
    startlisncb_(servaccepter_);
}

}
