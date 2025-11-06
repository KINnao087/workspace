#include <iostream>
#include <fstream>
#include <cstring>
#include "OOPSAC/OOPServer.h"

struct fileinfo {
    char filename[265];
    int filesize;
};

const std::string COPYDEST = "/home/user1/workspace/cpysrc.txt";
const int BUFFER_SIZE = 1024;

int main() {
    inza::server::Server server("0.0.0.0", 8086);

    if (!server.start()) {
        std::cerr << "Failed to start server." << std::endl;
        return -1;
    }

    std::cout << "server start listing..." << std::endl;

    char buffer[BUFFER_SIZE];
    while (true) {
        int cfd = server.accept();
        inza::socket::Socket clientSocket(cfd);
        if (!clientSocket.isValid()) {
            std::cerr << "Failed to accept client connection." << std::endl;
            continue;
        }
        std::cout << "client connected..." << std::endl;
        int len = clientSocket.receive(buffer, sizeof(buffer));
        if (len < 0) {
            continue;
        } else {
            buffer[len] = 0;
            fileinfo info;
            memcpy(&info, buffer, sizeof(info));
            std::cout << "接受的文件名：" << info.filename << " 接受的文件大小：" << info.filesize << std::endl;
            clientSocket.send("received!");
            std::cout << "开始接受" << std::endl;
            std::ofstream ofs(COPYDEST);
            
            int tot = 0;
            int rcnt = 0;
            while (tot < info.filesize) {
                int rlen = clientSocket.receive(buffer, sizeof(buffer));
                tot += rlen;
                rcnt++;
                ofs.write(buffer, rlen);                
            }
            std::cout << "接收完毕" << rcnt << std::endl;
        }
    }
    return 0;
}