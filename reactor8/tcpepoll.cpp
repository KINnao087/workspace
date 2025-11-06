//增加Eventloop类
#include <iostream>
#include "OOPServer.h"
using namespace inza;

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

    // info::InetAddr addr(argv[1], atoi(argv[2]));
    Server svr(argv[1], atoi(argv[2]));
    svr.start();

    return 0;
}