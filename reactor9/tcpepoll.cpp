//增加Eventloop类
#include <iostream>
#include <signal.h>
#include "EchoServer.h"
using namespace inza;
using ll = long long;
EchoServer* server;

void stop(int sig) {
    std::cout << "sig=" << sig << std::endl;
    server->stop();
    delete server;
    exit(0);
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cout << "usage: ./tcpepoll ip port" << std::endl;
        std::cout << "exapmle: ./tcpepoll 0.0.0.0 8088" << std::endl;
        return -1;
    }
    signal(SIGTERM, stop);
    signal(SIGINT, stop);
    // info::InetAddr addr(argv[1], atoi(argv[2]));
    server = new EchoServer(InetAddr(argv[1], atoi(argv[2])), 3, 3);
    server->start();

    return 0;
}