#pragma once 
#include <memory>
#include "OOPServer.h"
#include "Connection.h"
#include "ThreadPool.h"

namespace inza {
class EchoServer {
    using spConnection = std::shared_ptr<Connection>;
    Server* server_;
    ThreadPool* threadpool_;                            //工作线程
public:
    EchoServer(const InetAddr& addr, int subthreadcnt = 3, int workthreadcnt = 3);
    ~EchoServer();

    void start();
    void stop();

    void handleNewConnection(spConnection cliSock);
    void handleError(spConnection connection);
    void handleClose(spConnection connection);
    void handleRecvMessage(spConnection conn, std::shared_ptr<std::string> str);
    void handleSendMessage(spConnection conn, std::shared_ptr<std::string> str);
    void handleSendComplateLog(spConnection conn);
    void handleEpollTimeoutLog(EventLoop* loop);
    void handleLisnSockLog(Accepter* accept);

    void onMessage(spConnection conn, std::shared_ptr<std::string> str);
};

}