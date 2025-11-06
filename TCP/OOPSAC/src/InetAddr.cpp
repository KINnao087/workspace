#include "InetAddr.h"
#include <cstring>

namespace inza
{
    InetAddr::InetAddr(const std::string &ip, uint16_t port, int domain)
    {
        auto &_sockaddr = this->addr_;
        memset(&_sockaddr, 0, sizeof(_sockaddr));
        _sockaddr.sin_family = domain;
        _sockaddr.sin_addr.s_addr = inet_addr(ip.c_str());
        _sockaddr.sin_port = htons(port);
    }
    InetAddr::InetAddr(const sockaddr_in &addr) : addr_(addr) {}
    InetAddr::~InetAddr() {}

    std::string InetAddr::ip() const
    {
        return inet_ntoa(addr_.sin_addr);
    }
    uint16_t InetAddr::port() const
    {
        return ntohs(addr_.sin_port);
    }
    void InetAddr::setAddr(sockaddr_in& addr) {
        addr_ = addr;
    }
    const sockaddr* InetAddr::addr() const {
        return reinterpret_cast<const sockaddr *>(&addr_);
    }
}