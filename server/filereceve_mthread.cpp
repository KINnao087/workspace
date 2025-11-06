#include <iostream>
#include <fstream>
#include <cstring>
#include <thread>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include "OOPSAC/OOPServer.h"

struct fileinfo {
    char filename[265];
    int filesize;
};

const std::string COPYDEST = "/home/user1/workspace/cpysrc.txt";
const int BUFFER_SIZE = 1024;

static void reap(int) {
    int saved = errno;
    while (waitpid(-1, nullptr, WNOHANG) > 0) {}
    errno = saved;
}

int main() {
    // 安装 SIGCHLD 回收（避免僵尸）
    struct sigaction sa{};
    sa.sa_handler = reap;
    sa.sa_flags   = SA_RESTART | SA_NOCLDSTOP;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGCHLD, &sa, nullptr);

    inza::server::Server server("0.0.0.0", 8086);

    if (!server.start()) {
        std::cerr << "Failed to start server." << std::endl;
        return -1;
    }

    std::cout << "Server start listing..." << std::endl;

    char buffer[BUFFER_SIZE];
    while (true) {
        int cfd = server.accept();
        pid_t pid = fork();
        if (pid < 0) {
            close(cfd);
            std::cerr << "Fork err" << std::endl;
            return -1;
        } 
        if (pid > 0) {
            int stat = 0;
            close(cfd);
            while (waitpid(-1, &stat, WNOHANG) > 0) 
            continue;
        }

        // 以下是子进程需要执行的函数。
        {
            inza::socket::Socket clientSocket(cfd);
            if (!clientSocket.isValid()) {
                std::cerr << "Failed to accept client connection." << std::endl;
                exit(0);
            }
            std::cout << "Client connected. processed in the child process..." << std::endl;
            int len = clientSocket.receive(buffer, sizeof(buffer) - 1);
            if (len > 0) {
                buffer[len] = 0;
                fileinfo info;
                memcpy(&info, buffer, sizeof(info));
                std::cout << "接受的文件名：" << info.filename << " 接受的文件大小：" << info.filesize << std::endl;
                clientSocket.send("received!");
                std::cout << "开始接受" << std::endl;
                std::ofstream ofs(COPYDEST, std::ios::binary);
                
                int tot = 0;
                int rcnt = 0;
                while (tot < info.filesize) {
                    int rlen = clientSocket.receive(buffer, sizeof(buffer));
                    tot += rlen;
                    rcnt++;
                    ofs.write(buffer, rlen);                
                }
                std::cout << "接收完毕" << rcnt << std::endl;
                //打印
            }
            if (pid == 0) exit(0);
        }

    }
    return 0;
}