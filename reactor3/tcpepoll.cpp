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

    inza::server::Server lisnSock(argv[1], atoi(argv[2]), AF_INET, SOCK_STREAM | SOCK_NONBLOCK, IPPROTO_TCP);
    if (!lisnSock.start()) {std::cout << "start() failed! err: " << strerror(errno) << std::endl;return -1;}
    int lfd = lisnSock.getListenSockfd();
    if (lfd < 0) {std::cout << "Server init failed" << std::endl;return -1;}
    std::cout << "Server listionsock == " << lfd << std::endl;
    if (lfd >= FD_SETSIZE) {std::cout << "listen fd exceeds FD_SETSIZE" << std::endl;return -1;}

    //  设置lisnSock属性
    setLisnSock(lisnSock);

    inza::Epoll epoll;
    inza::info::Channel* lisChannel = new inza::info::Channel(&epoll, lfd, 1);
    lisChannel->enableReading();
    std::cout << 0 << std::endl;
    while (true) { // 事件循环
        auto a = epoll.loop();
        std::cout << 1 << std::endl;

        for (auto& e : a) {
            inza::info::Channel* cha = e;
            uint32_t event = e->events();
            if (event & EPOLLRDHUP) {
                std::cout << 2 << std::endl;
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
                        inza::setNonBlocking(cfd);
                        inza::info::Channel* cliChannel = new inza::info::Channel(&epoll, cfd);
                        cliChannel->enableReading();
                    }
                } else {
                    if (event & (EPOLLIN | EPOLLPRI)) {
                        static char buffer[1024];
                        inza::socket::Socket clientSock(cha->fd());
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
                                clientSock.close();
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