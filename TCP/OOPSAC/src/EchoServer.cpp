#include "EchoServer.h"
#include <unistd.h>
#include <sys/syscall.h>
#include <unistd.h>
// namespace inza {
// class EchoServer {
//     Server server;
// public:
//     EchoServer(InetAddr addr);
//     ~EchoServer();

//     void handleNewConnection(inza::Socket* cliSock);
//     void handleError(Connection* connection);
//     void handleClose(Connection* connection);
//     void handleMessage(Connection* conn, const char* s, int len);
//     void handleSendComplateLog(Connection* conn);
//     void handleEpollTimeoutLog(EventLoop* loop);
//     void handleLisnSockLog(Accepter* accept);
// };
namespace inza {
EchoServer::EchoServer(const InetAddr& addr, int subthreadcnt, int workthreadcnt) {
    threadpool_ = new ThreadPool(workthreadcnt, ThreadType::WORK);
    server_ = new Server(addr, subthreadcnt);

    server_->setClosecb(std::bind(&EchoServer::handleClose, this, std::placeholders::_1));                                                               // 连接断开
    server_->setErrorcb(std::bind(&EchoServer::handleError, this, std::placeholders::_1));                                                               // 错误连接
    server_->setSendMessagecb(std::bind(&EchoServer::handleSendMessage, this, std::placeholders::_1, std::placeholders::_2));     // 发送消息日志
    server_->setRecvMessagecb(std::bind(&EchoServer::handleRecvMessage, this, std::placeholders::_1, std::placeholders::_2));        // 接收消息日志
    server_->setNewConnectioncb(std::bind(&EchoServer::handleNewConnection, this, std::placeholders::_1));                                               // 新连接日志
    server_->setSendComplatecb(std::bind(&EchoServer::handleSendComplateLog, this, std::placeholders::_1));                                              // 发送回显完成日志
    server_->setStartLisncb(std::bind(&EchoServer::handleLisnSockLog, this, std::placeholders::_1));                                                     // 监听端口信息
    server_->setTimeoutcb(std::bind(&EchoServer::handleEpollTimeoutLog, this, std::placeholders::_1));                                                   // 超时
}
EchoServer::~EchoServer() {}

void EchoServer::start() {
    server_->start();
}
void EchoServer::stop() {
    server_->stop();     // 停止服务器的事件循环及其线程
    std::cout << "服务端已经终止" << std::endl;
    threadpool_->stop(); // 停止work线程
    std::cout << "work线程已关闭" << std::endl;
}


void EchoServer::handleNewConnection(spConnection cliconnection) {
    // printf("EchoServer::handleNewConnection() thread: %ld, type: %s\n", syscall(SYS_gettid));
    std::cout << *(cliconnection->clientSocket()) << "connected..." << std::endl;
}

void EchoServer::handleError(spConnection connection) {
    std::cout << "connection error: " << strerror(errno) << std::endl;
}

void EchoServer::handleClose(spConnection connection) {
    std::cout << "connection closed " << *(connection->clientSocket()) << std::endl;
}

void EchoServer::handleRecvMessage(spConnection conn, std::shared_ptr<std::string> str) {
    // printf("EchoServer::handleRecvMessage() thread: %ld\n", syscall(SYS_gettid));
    std::cout << "recv message: " << (*str) << " from " << *(conn->clientSocket()) << std::endl;
    // onMessage(conn, s, len);
    // printf("EchoServer::handleRecvMessage()  current thread is: %ld\n", syscall(SYS_gettid));

}

void EchoServer::handleSendMessage(spConnection conn, std::shared_ptr<std::string> str) {
    std::cout << "send message: " << (*str) << " to " << *(conn->clientSocket()) << std::endl;
    if (threadpool_->size() == 0) {
        onMessage(conn, str);
        return;
    }
    threadpool_->pushTask(std::bind(&EchoServer::onMessage, this, conn, str));
}

void EchoServer::handleSendComplateLog(spConnection conn) {
    std::cout << "send complated! for " << *(conn->clientSocket()) << std::endl;
}

void EchoServer::handleEpollTimeoutLog(EventLoop* loop) {
    std::cout << "loop timeout" << std::endl;
}

void EchoServer::handleLisnSockLog(Accepter* accept) {
    std::cout << "lisnsock " << accept->fd() << " start listing" << std::endl;
}

void EchoServer::onMessage(spConnection conn, std::shared_ptr<std::string> str) {
    // calc()
    // printf("EchoServer::onMessage  current thread is: %ld\n", syscall(SYS_gettid));
    // std::cout << "EchoServer::onMessage  " << *str << std::endl;
    conn->send(str);
}
}