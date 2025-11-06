#include <memory>
#include "Accepter.h"
#include "tools.h"
#include "InetAddr.h"
#include "Connection.h"

namespace inza {
Accepter::Accepter(EventLoop* loop, std::string ip, uint16_t port) : loop_(loop), lisnsock_(createNonblockSock()), lisnchannel_(loop_, lisnsock_.fd()){
    InetAddr addr(ip, port);
    // lisnSock_ = new Socket(createNonblockSock());
    lisnsock_.bind(addr);
    lisnsock_.listen();
    int lfd = lisnsock_.fd();
    
    //  设置lisnSock属性
    lisnsock_.setReuseAddr();
    lisnsock_.setNoDelay();
    lisnsock_.setReusePort();
    lisnsock_.setKeepAlive();
    
    // lisnChannel_ = new Channel(loop_, lisnSock_);
    lisnchannel_.setReadCallback(
        std::bind(
            &Accepter::newConnect,
            this
        )
    ); // 这里绑定函数的时候会将函数传入的参数保存一份, 这里由于预先传入了参数，所以可以绑定在std::function<void()>
    // lisnChannel_->enableReading();
}
Accepter::~Accepter(){
    // delete lisnSock_;
    // delete lisnChannel_;
}

void Accepter::newConnect() {
    while (true) {
        socklen_t len = sizeof(sockaddr_in);
        InetAddr tmpaddr;
        int cfd = lisnsock_.accept(tmpaddr, &len, SOCK_NONBLOCK);
        if ((cfd < 0) && (errno == EAGAIN)) {
            break;
        }

        // Socket* cliSocket = new Socket(cfd); // 这边new出来一个clientSocket然后交给Connection对象管理
        std::unique_ptr<Socket> cliSocket(new Socket(cfd));
        cliSocket->setAddr(tmpaddr);
        newConnectioncb_(std::move(cliSocket));         // 获得了新的sock然后回调Server中的newConnection函数，之后由Server创建新的Connection类来管理
    }
}

void Accepter::setNewConnectionCb(std::function<void(upSocket)> func) {
    newConnectioncb_ = func;
}
// void Accepter::setLisnLogcb(std::function<void(Accepter*)> func) {
//     lisnLogcb_ = func;
//     lisnLogcb_(this);
// }

int Accepter::fd() {
    return lisnsock_.fd();
}

void Accepter::enableReading() {
    lisnchannel_.enableReading();
}


}