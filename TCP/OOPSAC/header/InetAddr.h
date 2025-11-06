#pragma once

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string>

namespace inza
{
    class InetAddr
    {
    private:
        sockaddr_in addr_;

    public:
        InetAddr(const std::string &ip = "", uint16_t port = 0, int domain = AF_INET);
        InetAddr(const sockaddr_in &addr);
        ~InetAddr();

        std::string ip() const;
        uint16_t port() const;
        void setAddr(sockaddr_in& addr);
        // sockaddr *addr(); // addr成员可改
        const sockaddr *addr() const;
    };
}