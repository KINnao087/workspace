#include <iostream>
#include <cstring>
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include "tools.h"
#include "Epoll.h"
#include "Socket.h"
#include "OOPServer.h"
#include "Channel.h"
using namespace inza;
void setLisnSock(inza::server::Server& lisnSock)
{
    lisnSock.setReuseAddr();
    lisnSock.setNoDelay();
    lisnSock.setReusePort();
    lisnSock.setKeepAlive();
}

bool checkBlock(int sockfd) {
    int flags;
    return flags == 0;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "usage: ./tcpepoll ip port" << std::endl;
        std::cout << "exapmle: ./tcpepoll 0.0.0.0 8080" << std::endl;
    }

    info::InetAddr addr(argv[1], atoi(argv[2]));
    server::Server lisnSock(inza::createNonblockSock());
    lisnSock.start(addr);
    int lfd = lisnSock.getListenSockfd();
    std::cout << "Server listionsock == " << lfd << std::endl;

    //  设置lisnSock属性
    setLisnSock(lisnSock);

    Epoll epoll;
    info::Channel* lisChannel = new info::Channel(&epoll, lfd, 1);
    lisChannel->enableReading();
    while (true) { // 事件循环
        auto a = epoll.loop();

        for (auto& e : a) {
            info::Channel* cha = e;
            uint32_t event = e->events();
            if (event & EPOLLRDHUP) {
                std::cout << "client " << cha->fd() << " disconnected" << std::endl;
                close(cha->fd());
                delete cha;
            } else if (event & (EPOLLIN | EPOLLPRI)) {
                //如果是监听fd
                if (cha->fd() == lfd) {
                    while (true) {
                        int cfd = lisnSock.accept(nullptr, nullptr, SOCK_NONBLOCK);
                        if ((cfd < 0) && (errno == EAGAIN)) {
                            break;
                        }
                        std::cout << cfd << std::endl;
                        setNonBlocking(cfd);
                        info::Channel* cliChannel = new info::Channel(&epoll, cfd);
                        cliChannel->enableReading();
                    }
                } else {
                    if (event & (EPOLLIN | EPOLLPRI)) {
                        static char buffer[1024];
                        socket::Socket clientSock(cha->fd());
                        while (true) {
                            memset(buffer, 0, sizeof(buffer));

                            int rdlen = 0;
                            rdlen = clientSock.receive(buffer, sizeof(buffer) - 1);
                            if (rdlen > 0)
                            { // 成功接收数据
                                buffer[rdlen] = 0;
                                std::cout << "recv: " << buffer << std::endl;
                                bool ret = clientSock.send(buffer, rdlen);
                                if (ret == 0 && errno == EAGAIN) {
                                    std::cout << "resend err: " << strerror(errno) << std::endl;
                                    continue;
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
                                std::cout << "client " << clientSock.getSockfd() << " disconnected..." << std::endl;
                                delete cha;
                                epoll.erase(cha->fd());
                                break;
                            }
                        }
                    }
                }
            } else if (event & EPOLLOUT) {

            } else {

            }
            
        }
    }
    delete lisChannel;
    return 0;
}   