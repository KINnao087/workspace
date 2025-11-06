#pragma once
#include <string>
#include <utility>
#include <arpa/inet.h>
#include <cstring>
#include <string>

namespace inza {
struct Frame {
    size_t len = 0;
    const char* data = nullptr;
};

// 这里防止粘包和分包的方法是指定报文长度
class Buffer {
    std::string buf_;  // 缓冲区数据
    int16_t sep_;       // 0表示不做分割， 1是4字节分割， 2是分隔符分割
public:
    explicit Buffer(int16_t sep = 1);
    ~Buffer();

    // 追加数据
    void append(const char* dat, size_t len);  
    // 追加数据, 并在头部加上报文长度
    void frameAppend(const char* dat, size_t len); 
    // 追加数据
    void append(std::string& dat);                  
    // 追加数据, 并在头部加上报文长度
    void frameAppend(std::string& dat);             
    
    const char* data();                             // 获取数据首地址
    Frame peekFrame();                              // 获取一块数据
    bool peekFrame(std::string& s);
    void popFrame();                                // 删除一块数据
    size_t size();                                     // 缓冲区大小
    void clear();                                   // 清空缓冲区
    void eraseFront(size_t len);                       // 删除数据
};
}