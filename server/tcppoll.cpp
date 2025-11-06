#include <iostream>
#include <cstring>
#include "socket/Socket.h"
#include "OOPSAC/OOPServer.h"
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close
#include <poll.h>

int handle_cnt = 0;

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

    // fd_set是int[32] 是个1024位的bitset
    pollfd readfds[1024];
    for (auto& e : readfds) e.fd = -1;
    readfds[lfd].fd = lfd;
    readfds[lfd].events = POLLIN; // POLLIN 处理输入 POLLOUT 处理输出 如果都要处理 POLLIN | POLLOUT

    int maxfd = lfd;
    while (true) {
        //因为FD一系列的宏会导致set的改变，（clientfd增加货减少）导致无法正确处理。所以这里要拷贝一份
        int ret = poll(readfds, maxfd + 1, 10000);

        // 返回值小于0 则select失败，可能是资源不足
        if (ret < 0) {
            std::cout << "poll failed err" << " " << strerror(errno) << std::endl;
            break;
        }
        //返回值等于0 则超时
        if (ret == 0) {
            std::cout << "timeout" << std::endl;
            continue;
        }

        for (int i = 0; i <= maxfd; i++) {
            if ((readfds[i].revents & POLLIN) == 0 || readfds[i].fd == -1) continue;

            int curfd = readfds[i].fd;
            int event = readfds[i].revents;
            //如果是监听fd
            if (curfd == lfd) {
                int cfd = lisnSock.accept();
                if (cfd < 0) {
                    std::cout << "accept() failed err: " << strerror(errno) << std::endl;
                    continue;
                }

                readfds[cfd].fd = cfd;
                readfds[cfd].events = POLLIN;
                maxfd = std::max(maxfd, cfd);
            } else {
                char buffer[1024];
                memset(buffer, 0, sizeof(buffer));
                inza::socket::Socket clientSock(curfd);

                int rdlen = 0;
                while ((rdlen = clientSock.receive(buffer, sizeof(buffer) - 1)) > 0) {
                    buffer[rdlen] = 0;
                    std::cout << buffer << std::endl;
                }
                // rdlen = clientSock.receive(buffer, sizeof(buffer) - 1);
                // buffer[rdlen] = 0;
                // std::cout << buffer << std::endl;
                ::handle_cnt++;
                std::cout << "read completed! handle count: " << ::handle_cnt << std::endl;

                readfds[curfd].fd = -1;
                if (i == maxfd) {
                    for (int j = i - 1; j >= 0; j--) {
                        if (readfds[j].fd != -1) {
                            maxfd = j;
                            break;
                        }
                    }
                }
            }
        }

    }
}   