#include <iostream>
#include <cstring>
#include "OOPSAC/Socket.h"
#include "OOPSAC/OOPServer.h"
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close
#include <sys/epoll.h>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "usage: ./tcpselect ip port" << std::endl;
    }

    inza::server::Server lisnSock(argv[1], atoi(argv[2]));
    if (!lisnSock.start()) {
        std::cout << "start() failed! err: " << strerror(errno) << std::endl;
        return -1;
    }

    int lfd = lisnSock.getListenSockfd();
    if (lfd < 0) {
        std::cout << "Server init failed" << std::endl;
        return -1;
    }
    std::cout << "Server listionsock == " << lfd << std::endl;

    if (lfd >= FD_SETSIZE) {
        std::cout << "listen fd exceeds FD_SETSIZE" << std::endl;
        return -1;
    }

    //设置监听sock为非阻塞
    if (!lisnSock.setNonBlocking()) {
        std::cout << "set listenSock NonBlocking err " << strerror(errno) << std::endl;
        return -1;
    }



    // 创建epoll句柄
    int epollhandle = epoll_create(1);

    epoll_event ev;
    ev.data.fd = lfd; 
    ev.events = EPOLLIN | EPOLLET;    // 让EPOLL监视它的读事件  EPOLLET -- epoll edge trigger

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
            //如果是监听fd
            if (curfd == lfd) {
                while (true) {
                    int cfd = lisnSock.accept();
                    if ((cfd < 0) && (errno == EAGAIN)) {
                        // std::cout << "accept() failed err: " << strerror(errno) << std::endl;
                        break;
                    }
                    epoll_event cev;
                    cev.data.fd = cfd;
                    cev.events = EPOLLOUT | EPOLLET;
                    epoll_ctl(epollhandle, EPOLL_CTL_ADD, cfd, &cev);
                }
            } else {
                // static int handle_cnt = 0;
                // static char buffer[1024];
                // memset(buffer, 0, sizeof(buffer));
                // inza::socket::Socket clientSock(curfd);
                
                // int rdlen = 0;
                // while ((rdlen = clientSock.receive(buffer, sizeof(buffer) - 1)) > 0) {
                //     buffer[rdlen] = 0;
                // }
                // std::cout << "read completed! handle count: " << ++handle_cnt << std::endl;
                
                inza::socket::Socket* clientSock = new inza::socket::Socket(curfd);
                if (!clientSock->setNonBlocking()) {
                    std::cout << "set clientSock NonBlocking err " << strerror(errno) << std::endl;
                    return -1;
                }

                //设置发送缓冲区大小
                int size = 4096; // 或更小
                setsockopt(curfd, SOL_SOCKET, SO_SNDBUF, &size, sizeof(size));
                const std::string s = "219837198759875983247945873498574359";
                std::cout << "trigger write event" << std::endl;
                while (true) {
                    if (!clientSock->send(s)) {
                        if (errno == EAGAIN) {
                            std::cout << "write buffer full" << std::endl;
                            break;
                        }
                    }
                }

                // epoll_ctl(epollhandle, EPOLL_CTL_DEL, curfd, nullptr);
            }
        }
    }
}   