#include <iostream>
#include <cstring>
#include "socket/Socket.h"
#include "OOPSAC/OOPServer.h"
#include <sys/select.h>  // select, fd_set, FD_* 宏
#include <sys/time.h>    // struct timeval
#include <unistd.h>      // read, write, close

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
    fd_set readfds;
    FD_ZERO(&readfds);
    FD_SET(lfd, &readfds);

    int maxfd = lfd;
    while (true) {
        struct timeval timeout;
        timeout.tv_sec = 10; //设置超时时间为十秒钟
        timeout.tv_usec = 0;

        //因为FD一系列的宏会导致set的改变，（clientfd增加货减少）导致无法正确处理。所以这里要拷贝一份
        fd_set tmpfds = readfds;
        int ret = select(maxfd + 1, &tmpfds, NULL, NULL, &timeout); // 这里的select()只是一个给你报告的函数，它不会替你管理缓冲池，但是它会清理那些未就绪的fd。因为我们在处理的时候只关心已就绪的，所以它会清除。

        // 返回值小于0 则select失败，可能是资源不足
        if (ret < 0) {
            std::cout << "select failed" << std::endl;
            break;
        }

        //返回值等于0 则超时
        if (ret == 0) {
            std::cout << "timeout" << std::endl;
            continue;
        }

        // std::cout << "maxfd: " << maxfd << std::endl;
        for (int i = 0; i <= maxfd; i++) {
            if (!FD_ISSET(i, &tmpfds)) continue;

            //如果是监听fd
            if (i == lfd) {
                int cfd = lisnSock.accept();
                if (cfd < 0) {
                    std::cout << "accept() failed err: " << strerror(errno) << std::endl;
                    continue;
                }

                FD_SET(cfd, &readfds);
                maxfd = std::max(maxfd, cfd);
            } else {
                char buffer[1024];
                memset(buffer, 0, sizeof(buffer));
                inza::socket::Socket clientSock(i);

                int rdlen = 0;
                while ((rdlen = clientSock.receive(buffer, sizeof(buffer) - 1)) > 0) {
                    buffer[rdlen] = 0;
                    // std::cout << "rdlen: " << rdlen << std::endl;
                    // std::cout << "message: " << buffer << std::endl;
                }

                // std::cout << "read completed!" << std::endl;
                FD_CLR(i, &readfds);
                if (i == maxfd) {
                    for (int j = i - 1; j >= 0; j--) {
                        if (FD_ISSET(j, &readfds)) {
                            maxfd = j;
                            break;
                        }
                    }
                }
            }
        }

    }
}   