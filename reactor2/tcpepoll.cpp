#include <iostream>
#include <cstring>
#include "Socket.h"
#include "OOPServer.h"
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/tcp.h>
#include <fcntl.h>
void setLisnSock(inza::server::Server& lisnSock)
{
    // 设置监听sock为非阻塞
    // if (!lisnSock.setNonBlocking())
    // {
    //     std::cout << "set listenSock NonBlocking err " << strerror(errno) << std::endl;
    //     exit(-1);
    // }

    int opt = 1;
    setsockopt(lisnSock.getListenSockfd(), SOL_SOCKET, SO_REUSEADDR, &opt, static_cast<socklen_t>(sizeof opt)); //可复用地址
    setsockopt(lisnSock.getListenSockfd(), SOL_SOCKET, TCP_NODELAY, &opt, static_cast<socklen_t>(sizeof opt));  //减少延迟
    setsockopt(lisnSock.getListenSockfd(), SOL_SOCKET, SO_REUSEPORT, &opt, static_cast<socklen_t>(sizeof opt)); //
    setsockopt(lisnSock.getListenSockfd(), SOL_SOCKET, SO_KEEPALIVE, &opt, static_cast<socklen_t>(sizeof opt)); //心跳
}

bool checkBlock(int sockfd) {
    int flags;

    if (flags == 0) {
        return 1;
    } else {
        return 0;
    }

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

    //设置lisnSock属性
    setLisnSock(lisnSock);

    // 创建epoll句柄
    int epollhandle = epoll_create(1);

    epoll_event ev;
    ev.data.fd = lfd; 
    ev.events = EPOLLIN;    // 让EPOLL监视它的读事件  EPOLLET -- epoll edge trigger

    epoll_ctl(epollhandle, EPOLL_CTL_ADD, lfd, &ev);

    const int MAX_EVS = 30;
    epoll_event evs[MAX_EVS];
    while (true) { // 事件循环
        int ret = epoll_wait(epollhandle, evs, MAX_EVS, -1);

        if (ret < 0) {
            std::cout << "poll failed err" << " " << strerror(errno) << std::endl;
            break;
        }
        if (ret == 0) {
            std::cout << "timeout" << std::endl;
            continue;
        }

        for (int i = 0; i < ret; i++) {
            int curfd = evs[i].data.fd;
            int event = evs[i].events;
            if (event & EPOLLRDHUP) {
                std::cout << "client " << curfd << " disconnected" << std::endl;
                close(curfd);
            } else if (event & (EPOLLIN | EPOLLPRI)) {
                //如果是监听fd
                if (curfd == lfd) {
                    while (true) {
                        int cfd = lisnSock.accept(nullptr, nullptr, SOCK_NONBLOCK);
                        if ((cfd < 0) && (errno == EAGAIN)) {
                            // std::cout << "accept() failed err: " << strerror(errno) << std::endl;
                            break;
                        }
                        epoll_event cev;
                        cev.data.fd = cfd;
                        cev.events = EPOLLIN;
                        std::cout << cfd << std::endl;
                        // if (checkBlock(cfd)) std::cout << "block" << std::endl;
                        // else std::cout << "Non block" << std::endl;
                        epoll_ctl(epollhandle, EPOLL_CTL_ADD, cfd, &cev);
                    }
                } else {
                    if (evs[i].events & (EPOLLIN | EPOLLPRI)) {
                        static char buffer[1024];
                        inza::socket::Socket clientSock(curfd);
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
                                epoll_ctl(epollhandle, EPOLL_CTL_DEL, curfd, nullptr);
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
}   