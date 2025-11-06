#pragma once

namespace inza {
    int createNonblockSock();
    int setNonBlocking(int sockfd_);
    int createTimerFd(int sec = 3);
    void resetTimerFd(int tfd, int sec = 3);
}
