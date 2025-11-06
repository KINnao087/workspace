#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <cstring>
#include <string>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include "Socket.h"
#include "InetAddr.h"

namespace inza {

    // Socket::Socket(const std::string& ip, uint16_t port,
    //         int sockfd, int __domain, int __type, int __protocol)
    //         : addr_(ip, port), sockfd_(sockfd), protocol_(__protocol), type_(__type),
    //         valid_(false), isblocking_(true)
    // {
    //     if (sockfd_ == -1) {
    //         sockfd_ = ::socket(__domain, __type, __protocol);
    //     }
    //     if (sockfd_ < 0) {
    //         std::cerr << "Failed to create socket! errno: " << errno
    //                 << ", errinfo: " << strerror(errno) << std::endl;
    //         valid_ = false;
    //     } else {
    //         valid_ = true;
    //     }
    //     if (type_ & SOCK_NONBLOCK) isblocking_ = false;
    //     else isblocking_ = true;
    // }

    // Socket::Socket(const inza::info::InetAddr& addr,
    //             int sockfd, int __domain, int __type, int __protocol)
    //     : addr_(addr), sockfd_(sockfd), protocol_(__protocol), type_(__type),
    //     valid_(false), isblocking_(true)
    // {
    //     if (sockfd_ == -1) {
    //         sockfd_ = ::socket(__domain, __type, __protocol);
    //     }
    //     if (sockfd_ < 0) {
    //         std::cerr << "Failed to create socket! errno: " << errno
    //                 << ", errinfo: " << strerror(errno) << std::endl;
    //         valid_ = false;
    //     } else {
    //         valid_ = true;
    //     }
    //     if (type_ & SOCK_NONBLOCK) isblocking_ = false;
    //     else isblocking_ = true;
    // }

    // Socket::Socket(int sockfd)
    //     : addr_("0.0.0.0", 8080), sockfd_(sockfd),
    //     protocol_(IPPROTO_TCP), type_(SOCK_STREAM),
    //     valid_(false), isblocking_(true)
    // {
    //     valid_ = (sockfd_ >= 0);
    //     if (!valid_) {
    //         std::cerr << "Invalid socket descriptor: " << sockfd_ << std::endl;
    //     }
    //     isblocking_ = true;
    // }

    
    Socket::Socket(int sockfd)
        : sockfd_(sockfd),
        protocol_(IPPROTO_TCP), type_(SOCK_STREAM),
        // valid_(false);
        isblocking_(true)
    {
        // valid_ = (sockfd_ >= 0);
        // if (!valid_) {
        //     std::cerr << "Invalid socket descriptor: " << sockfd_ << std::endl;
        // }
        isblocking_ = true;
    }

    Socket::~Socket() {
        this->close();
        sockfd_ = -1;
        // valid_ = false;
    }

    bool Socket::close() {
        bool ret = true;
        if (sockfd_ >= 0) {
            ::close(sockfd_);
            sockfd_ = -1;
            // valid_ = false;
            return ret;
        }
        ret = false;
        // std::cerr << "inza::Socket close err: " << strerror(errno) << std::endl;
        return ret;
    }

    int Socket::accept(InetAddr& clientaddr, socklen_t* len, int type) {
        sockaddr_in tmp;
        int clientfd = ::accept4(sockfd_, reinterpret_cast<sockaddr*>(&tmp), len, type);
        clientaddr.setAddr(tmp);
        return clientfd;
    }

    bool Socket::bind(const inza::InetAddr& addr) {
        bool ret = (::bind(sockfd_, addr.addr(), sizeof(sockaddr_in)) == 0);
        // if (!ret) {
        //     std::cerr << "inza::Socket bind err: " << strerror(errno) << std::endl;
        // }
        return ret;
    }

    bool Socket::listen() {
        bool ret = (::listen(sockfd_, SOMAXCONN) == 0);
        // if (!ret) {
        //     std::cerr << "inza::Socket listen err: " << strerror(errno) << std::endl;
        // }
        return ret;
    }

    bool Socket::connect(const inza::InetAddr& addr) {
        int ret = ::connect(sockfd_, addr.addr(), sizeof(sockaddr_in));
        // if (!ret) {
        //     std::cerr << "inza::Socket connect err: " << strerror(errno) << std::endl;
        // }
        return (ret == 0);
    }

    bool Socket::isConnect() {
        if (sockfd_ < 0) return false;

        int err = 0;
        socklen_t len = sizeof(err);
        if (getsockopt(sockfd_, SOL_SOCKET, SO_ERROR, &err, &len) < 0) {
            // std::cerr << "inza::Socket isConnect err: " << strerror(errno) << std::endl;
            return false;
        }
        if (err == 0) {
            return true;
        }
        errno = err;
        return false;
    }

    int Socket::__send(const std::string& data) {
        return ::send(sockfd_, data.c_str(), data.size(), 0);
    }

    int Socket::__send(const char* data, int len) {
        return ::send(sockfd_, data, len, 0);
    }

    int Socket::receive(char* buffer, size_t len) {
        int received = ::recv(sockfd_, buffer, len, 0);
        return received;
    }

    int Socket::send(const std::string& data) {
        return __send(data);
    }

    int Socket::send(const char* data, int len) {
        return __send(data, len);
    }

    // const inza::info::InetAddr& Socket::getSockAddr() const {
    //     return addr_;
    // }

    // bool Socket::isValid() const {
    //     return valid_;
    // }

    int Socket::fd() const {
        return sockfd_;
    }

    const InetAddr& Socket::addr() const{
        return addr_;
    }

    // 设置非阻塞模式
    bool Socket::setNonBlocking() {
        if (sockfd_ < 0) {
            errno = EBADF;
            // std::cerr << "inza::Socket setNonBlocking err: " << strerror(errno) << std::endl;
            return false;
        }

        int flag = fcntl(sockfd_, F_GETFL, 0);
        if (flag == -1) {
            // std::cerr << "inza::Socket setNonBlocking err: " << strerror(errno) << std::endl;
            return false;
        }

        if (flag & O_NONBLOCK) {
            isblocking_ = false;
            return true;
        }

        if (fcntl(sockfd_, F_SETFL, flag | O_NONBLOCK) == -1) {
            // std::cerr << "inza::Socket setNonBlocking err: " << strerror(errno) << std::endl;
            return false;
        }

        isblocking_ = false;
        return true;
    }

    // 设置为阻塞模式
    bool Socket::setBlocking() {
        if (sockfd_ < 0) {
            errno = EBADF;
            // std::cerr << "inza::Socket setBlocking err: " << strerror(errno) << std::endl;
            return false;
        }

        int flag = fcntl(sockfd_, F_GETFL, 0);
        if (flag == -1) {
            // std::cerr << "inza::Socket setBlocking err: " << strerror(errno) << std::endl;
            return false;
        }

        if (!(flag & O_NONBLOCK)) {
            isblocking_ = true;
            return true;
        }

        if (fcntl(sockfd_, F_SETFL, flag & ~O_NONBLOCK) == -1) {
            // std::cerr << "inza::Socket setBlocking err: " << strerror(errno) << std::endl;
            return false;
        }

        isblocking_ = true;
        return true;
    }

    bool Socket::isBlocking() {
        return isblocking_;
    }

    bool Socket::setSendBufferSize(int bytes) {
        if (sockfd_ < 0) { 
            errno = EBADF;
            std::cerr << "inza::Socket setSendBufferSize err: " << strerror(errno) << std::endl;
            return false;
        }
        if (bytes <= 0) { 
            errno = EINVAL;
            std::cerr << "inza::Socket setSendBufferSize err: " << strerror(errno) << std::endl;
            return false;
        }
        int v = bytes;
        socklen_t len = sizeof(v);
        if (::setsockopt(sockfd_, SOL_SOCKET, SO_SNDBUF, &v, len) == -1) {
            std::cerr << "inza::Socket setSendBufferSize err: " << strerror(errno) << std::endl;
            return false;
        }
        return true;
    }

    bool Socket::setRecvBufferSize(int bytes) {
        if (sockfd_ < 0) { 
            errno = EBADF; 
            std::cerr << "inza::Socket setRecvBufferSize err: " << strerror(errno) << std::endl;
            return false;
        }
        if (bytes <= 0) { 
            errno = EINVAL;
            std::cerr << "inza::Socket setRecvBufferSize err: " << strerror(errno) << std::endl;
            return false;
        }
        int v = bytes;
        socklen_t len = sizeof(v);
        if (::setsockopt(sockfd_, SOL_SOCKET, SO_RCVBUF, &v, len) == -1) {
            std::cerr << "inza::Socket setRecvBufferSize err: " << strerror(errno) << std::endl;
            return false;
        }
        return true;
    }

    // 获得发送缓冲区大小
    int Socket::getSendBufferSize() const {
        if (sockfd_ < 0) { errno = EBADF; return -1; }
        int v = 0;
        socklen_t len = sizeof(v);
        if (::getsockopt(sockfd_, SOL_SOCKET, SO_SNDBUF, &v, &len) == -1) {
            std::cerr << "inza::Socket getSendBufferSize err: " << strerror(errno) << std::endl;
            return -1;
        }
        return v;
    }

    // 设置接收缓冲区大小
    int Socket::getRecvBufferSize() const {
        if (sockfd_ < 0) { errno = EBADF; return -1; }
        int v = 0;
        socklen_t len = sizeof(v);
        if (::getsockopt(sockfd_, SOL_SOCKET, SO_RCVBUF, &v, &len) == -1) {
            std::cerr << "inza::Socket getRecvBufferSize err: " << strerror(errno) << std::endl;
            return -1;
        }
        return v;
    }

    // 设置属性
    
    void Socket::setReuseAddr() {
        int opt = 1;
        setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, &opt, static_cast<socklen_t>(sizeof opt)); 
    }
    //无延迟发送
    void Socket::setNoDelay() {
        int opt = 1;
        setsockopt(sockfd_, SOL_SOCKET, TCP_NODELAY,  &opt, static_cast<socklen_t>(sizeof opt)); 
    }
    // 地址可复用
    void Socket::setReusePort() {
        int opt = 1;
        setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, &opt, static_cast<socklen_t>(sizeof opt)); 
    }
    //心跳
    void Socket::setKeepAlive() {
        int opt = 1;
        setsockopt(sockfd_, SOL_SOCKET, SO_KEEPALIVE, &opt, static_cast<socklen_t>(sizeof opt)); 
    }
    // 设置地址
    void Socket::setAddr(const InetAddr& addr) {
        addr_ = addr;
    }

    //日志打印
    std::ostream& operator<<(std::ostream& out, const inza::Socket& sock) {
        out << "(ip = " << sock.addr_.ip()
            << ",port = " << sock.addr_.port()
            << ",sockfd = " << sock.sockfd_ << ")";
        return out;
    }

} // namespace inza