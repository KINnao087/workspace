#include "Buffer.h"
#include <iostream>
// class Buffer {
//     std::string buf_;  
// public:
//     Buffer();
//     ~Buffer();

//     void append(const char* dat, int len);          // 追加数据
//     const char* data();                             // 数据首地址
//     size_t size();                                  // 缓冲区大小
//     void clear();                                   // 清空缓冲区
// };

namespace inza {
// 这里防止粘包和分包的方法是指定报文长度
// 构造函数
Buffer::Buffer(int16_t sep) : sep_(sep) {}
// 析构函数
Buffer::~Buffer() {}

// 追加数据
void Buffer::append(const char* dat, size_t len) {
    buf_.append(dat, len);
}
// 追加字符串数据
void Buffer::append(std::string& dat) {
    append(dat.c_str(), dat.size());
} 

// 追加数据并在头部加上报文长度
void Buffer::frameAppend(const char* dat, size_t len) {
    if (sep_ == 0) append(dat, len);
    else if (sep_ == 1) {
        buf_.append((char*)(&len), sizeof(len));
        buf_.append(dat, len);
    } else if (sep_ == 2) {
        buf_.append(dat, len);
        buf_.append("\r\n", 2);
    }
}

// 追加字符串数据，并在头部加上报文长度
void Buffer::frameAppend(std::string& dat) {
    frameAppend(dat.c_str(), dat.size());
}

// 获取数据首地址
const char* Buffer::data() {
    return buf_.data();
}

// 读取一块数据：第一个是长度，第二个是内容首地址。不删除数据
Frame Buffer::peekFrame() {
    if (sep_ == 0) return {buf_.size(), buf_.data()};
    else if (sep_ == 1) {
        if (size() < (int)sizeof(int)) return {0, nullptr};  // 数据不足，返回空帧
        size_t len = 0;
        memcpy(&len, data(), sizeof(len));  // 获取数据长度
        if (len > size() - sizeof(len)) return {0, nullptr};  // 数据不完整，返回空帧
        return {len, data() + sizeof(len)};  // 返回长度和数据指针
    } else if (sep_ == 2) {
        size_t p = buf_.find("\r\n");
        while (p < buf_.size() - 1 && buf_.substr(p, 2) != "/r/n") p++;
        if (p == std::string::npos) return {0, nullptr};
        else return {p, buf_.data()};
    } return {0, nullptr};
}
bool Buffer::peekFrame(std::string& s) {
    // std::cout << "buf 1" << std::endl;
    if (sep_ == 0) s = buf_;
    else if (sep_ == 1) {
        // std::cout << "buf 2" << std::endl;
        if (size() < sizeof(size_t)) return false;  // 数据不足
        size_t len = 0;
        memcpy(&len, data(), sizeof(len)); 
        // std::cout << "buf len: " << len << std::endl;
        if (len > size() - sizeof(len)) {return false;}
        s = buf_.substr(sizeof(size_t), len);
        // std::cout << "peekFrame: " << s << std::endl;
    } else if (sep_ == 2) {
        size_t p = buf_.find("\r\n");
        if (p == std::string::npos) s = buf_.substr(0, p);
        else return false;
    }
    return true;
}

// 删除一块数据
void Buffer::popFrame() {
    if (sep_ == 0) {
        clear();
    } else if (sep_ == 1) {
        if (size() < sizeof(size_t)) return;  // 数据不足，不执行删除操作
        size_t len = 0;
        memcpy(&len, data(), sizeof(len));  // 获取帧长度
        if (len <= 0) return;  // 长度无效，不进行删除
        if (size() < len + sizeof(len)) return;  // 数据不足，无法删除
        // 删除已经读取的数据
        eraseFront(len + sizeof(len));
    } else if (sep_ == 2) {
        size_t p = buf_.find("\r\n");
        if (p != std::string::npos) eraseFront(p + 2);
    }
}

// 缓冲区大小
size_t Buffer::size() {
    return buf_.size();
}

// 清空缓冲区
void Buffer::clear() {
    buf_.clear();
}

// 删除指定长度的数据
void Buffer::eraseFront(size_t len) {
    buf_.erase(0, len);  // 从缓冲区头部删除指定长度的数据
}

}

// b inza::Connection::onMessage