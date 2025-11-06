#include <iostream>
#include <ctime>
#include <chrono>
#include <fstream>
#include <cstring>
#include <string>
#include <thread>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/poll.h>
#include "OOPClient.h"
#include "tools.h"

struct fileinfo {
    char filename[265];
    int filesize;
};

int get_file_size(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0) return st.st_size;
    return -1;
}
/**
 * 解释一下三次握手的流程。
 * 客户端先发送connect请求(SYN) 如果对方有防火墙则返回超时，如果对方没有监听则返回拒绝监听。
 * 服务器在收到请求后会先返回(SYN+ACK)
 * 接着，客户端在收到SYN+ACK后，会发送sockfd，从而使得服务端得到clientsockfd
 * 至此，开始数据传输。
 */
int cnt = 0;

void solve() {
    inza::client::Client csock(inza::createNonblockSock());
    inza::info::InetAddr addr("127.0.0.1", 8080);
    csock.setNonBlocking();
    while (true) {
        bool ret = csock.connect(addr);
        if (ret) {
            std::cout << "connection ok" << std::endl;
            break;
        } else if (!ret && errno == EINPROGRESS) {
            pollfd fds;
            fds.fd = csock.getSockfd();
            poll(&fds, 1, 100);

            if (fds.revents == POLLOUT) {
                std::cout << "connection ok" << std::endl;
                break;
            } else {
                std::cout << "connection failed try again" << std::endl;
                continue;
            }
        } else {
            std::cout << "connect failed err: " << strerror(errno) << std::endl;
            return;
        }
    }

    //记录开始时间
    auto start = std::chrono::high_resolution_clock::now();

    std::string sendstr = "hello";
    // for (int i = 1; i <= 1000; i++) 
        if (!csock.send(sendstr)) {
            if (errno == EAGAIN) {
                std::cout << "send failed err" << strerror(errno) << std::endl;
                return;
            }
        }
    std::cout << "send ok" << std::endl;

    const int BUFFER_SIZE = 512;
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, sizeof(buffer) - 1);
    int curfd = csock.getSockfd();
    // while (true) {
        memset(buffer, 0, sizeof(buffer));

        int rdlen = 0;
        rdlen = csock.receive(buffer, sizeof(buffer) - 1);
        if (rdlen > 0)
        { // 成功接收数据
            buffer[rdlen] = 0;
            std::cout << "recv: " << buffer << std::endl;
            break;
        }
        else if (rdlen == -1 && errno == EINTR)
        { // 读取过程中信号中断
            std::cout << "信号中断" << std::endl;
            continue;
        }
        else if (rdlen == -1 && ((errno == EAGAIN) || (errno == EWOULDBLOCK))) // 没读到
        {
            continue;
        } else if (rdlen == 0) // 连接断开
        {
            std::cout << "server " << csock.getSockfd() << " disconnected..." << std::endl;
            close(curfd);
            break;
        }
    // }

    auto end = std::chrono::high_resolution_clock::now();
    auto cost = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "completed! cost time: " << cost.count() << "ms" << std::endl;
}

int main(int argc, char *argv[]) {
    solve();
}
