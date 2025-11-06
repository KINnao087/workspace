#include <iostream>
#include "OOPClient.h"
#include "Socket.h"
#include <string>
#include <cstring>
#include <arpa/inet.h>

namespace inza {
    Client::Client(int sockfd) : clientSocket_(sockfd) {}
    
    bool Client::connect(const inza::InetAddr &addr)
    {
        return this->isinit_ = clientSocket_.connect(addr);
    }
    bool Client::isInit() const
    {
        return isinit_;
    }
    bool Client::send(const std::string &data)
    {
        return clientSocket_.send(data);
    }
    bool Client::send(const char *data, int size)
    {
        return clientSocket_.send(data, size);
    }
    int Client::receive(char buffer[], size_t len)
    {
        return clientSocket_.receive(buffer, len);
    }
    // sockaddr_in Client::getSockAddr() const {
    //     auto ret = clientSocket_.getSockAddr();
    //     return *reinterpret_cast<sockaddr_in*>(&ret);
    // }
    int Client::fd() const
    {
        if (isInit())
        {
            return clientSocket_.fd();
        }
        return -1;
    }
    int Client::setBlocking()
    {
        return clientSocket_.setBlocking();
    }
    int Client::setNonBlocking()
    {
        return clientSocket_.setNonBlocking();
    }

}
// Client::Client(const std::string& ip, int port, int __domain, int __type, int __protocol)
//          : clientSocket(ip, port, -1, __domain, __type, __protocol) {
// }
