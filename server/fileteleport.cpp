#include <iostream>
#include <fstream>
#include <cstring>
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

int solve(int argc, char *argv[]) {
    inza::client::Client client("0.0.0.0", 8086);
    client.connect();

    std::string SRC = argv[1];
    fileinfo info;
    memset(&info, 0, sizeof(info));
    strcpy(info.filename, SRC.c_str());
    info.filesize = get_file_size(SRC);

    std::cout << "发送的文件名：" << info.filename << " 发送的文件大小：" << info.filesize << std::endl;
    client.send((char*)(&info), sizeof(info));
    char buffer[256];
    int len = client.receive(buffer, sizeof(buffer));
    if (len < 0) {
        std::cout << "接收失败" << std::endl;
        return -1;
    }
    buffer[len] = 0;
    if (strcmp(buffer, "received!") != 0) {
        std::cout << "接收失败" << std::endl;
        return -1;
    } else {
        std::cout << "对方接受成功 接下来开始进一步的传输" << std::endl;
        int tot = 0;
        std::ifstream ifs(SRC);
        if (!ifs) {
            std::cout << "无法打开文件" << SRC << " 请检查文件是否存在" << std::endl;
            return -1;
        }
        std::cout << "开始传输文件内容" << std::endl;

        while (true) {
            ifs.read(buffer, sizeof(buffer));
            if (ifs.gcount() <= 0) {
                std::cout << "发送完毕" << std::endl;
                return 0;
            }
            client.send(buffer, ifs.gcount());
        } 
    }
    return 0;
}

int main(int argc, char *argv[]) {
    while (cnt < 100) {
        solve(argc, argv);
        cnt++;
        sleep(1);
    }
}
