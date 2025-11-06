//增加Eventloop类
#include <iostream>
#include <cstring>
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <functional>
#include "tools.h"
#include "Epoll.h"
#include "Socket.h"
#include "OOPServer.h"
#include "Channel.h"
#include "EventLoop.h"
using namespace inza;
void setLisnSock(inza::server::Server& lisnSock)
{
    lisnSock.setReuseAddr();
    lisnSock.setNoDelay();
    // lisnSock.setReusePort();
    lisnSock.setKeepAlive();
}

bool checkBlock(int sockfd) {
    int flags;
    return flags == 0;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "usage: ./tcpepoll ip port" << std::endl;
        std::cout << "exapmle: ./tcpepoll 0.0.0.0 8088" << std::endl;
        return -1;
    }

    info::InetAddr addr(argv[1], atoi(argv[2]));
    server::Server lisnSock(inza::createNonblockSock());
    lisnSock.start(addr);
    int lfd = lisnSock.getListenSockfd();
    std::cout << "Server listionsock == " << lfd << std::endl;

    //  设置lisnSock属性
    setLisnSock(lisnSock);

    EventLoop elp;
    info::Channel* lisChannel = new info::Channel(&elp, lfd);
    lisChannel->setReadCallback(std::bind(&inza::info::Channel::newConnect, lisChannel, std::ref(lisnSock)));
    lisChannel->enableReading();
    elp.run();

    // Epoll epoll;
    // info::Channel* lisChannel = new info::Channel(&epoll, lfd);
    // lisChannel->setReadCallback(std::bind(&inza::info::Channel::newConnect, lisChannel, std::ref(lisnSock)));
    // lisChannel->enableReading();
    // while (true) { // 事件循环
    //     std::vector<inza::info::Channel*> a = epoll.loop();
    //     for (auto& e : a) {
    //         e->handleEvent();
    //     }
    // }

    delete lisChannel;
    return 0;
}   