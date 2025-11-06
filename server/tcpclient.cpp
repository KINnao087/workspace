#include <iostream>
#include <ctime>
#include <chrono>
#include <fstream>
#include <cstring>
#include <string>
#include <thread>
#include <sys/stat.h>
#include <unistd.h>
#include "OOPSAC/OOPClient.h"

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
    inza::client::Client csock("127.0.0.1", 8080);
    if (!csock.connect()) {
        std::cout << "connect filed! err" << strerror(errno) << std::endl;
        return;
    }

    std::cout << "connected" << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    // std::string str = "hello";
    // for (int i = 0; i < 12000; i++) {
    //     if (!csock.send(str)) {
    //         std::cout << "send failed err" << strerror(errno) << std::endl;
    //         return;
    //     }
    // }

    const int BUFFER_SIZE = 512;
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, sizeof(buffer));
    while (true) {
        int ret = csock.receive(buffer, BUFFER_SIZE - 1);
        buffer[ret] = 0;
        // std::cout << buffer << std::endl;
        // sleep(1);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto cost = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "completed! cost time: " << cost.count() << "ms" << std::endl;
}

int main(int argc, char *argv[]) {
    solve();
}
