#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <cstring>
#include <string>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/timerfd.h>
#include "tools.h"

namespace inza {
    int createNonblockSock() {
        int ret = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, IPPROTO_TCP);
        if (ret < 0) {
            std::cerr << "sock filed" << std::endl; exit(-1);
        }
        return ret;
    }
    int setNonBlocking(int sockfd_) {
        int flag = fcntl(sockfd_, F_GETFL, 0);
        if (fcntl(sockfd_, F_SETFL, flag | O_NONBLOCK) == -1) {
            std::cerr << "in func setNonBlocking() err : " << strerror(errno) << std::endl;
        } return sockfd_;
    }
    // 创建一个定时器fd
    int createTimerFd(int sec) {
        int tfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC|TFD_NONBLOCK);
        itimerspec timeout;
        memset(&timeout, 0, sizeof(itimerspec));
        timeout.it_value.tv_sec = sec;
        timeout.it_value.tv_nsec = 0;
        timerfd_settime(tfd, 0, &timeout, 0);
        return tfd;
    }

    void resetTimerFd(int tfd, int sec) {
        itimerspec timeout;
        memset(&timeout, 0, sizeof(itimerspec));
        timeout.it_value.tv_sec = sec;
        timeout.it_value.tv_nsec = 0;
        timerfd_settime(tfd, 0, &timeout, 0);
    }
}