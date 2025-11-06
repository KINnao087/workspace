#include <cstring>
#include <iostream>
#include <sys/epoll.h>
#include <unistd.h>
#include "Epoll.h"
#include "Channel.h"

namespace inza {
    Epoll::Epoll() {
        if ((epollfd_ = ::epoll_create(1)) == -1) {
            std::cerr << "in inza::Epoll: epoll create err " << strerror(errno) << std::endl;
        } 
    }
    
    Epoll::~Epoll() {
        ::close(epollfd_);
    }

    void Epoll::insert(Channel* ch, uint32_t ty) {
        epoll_event ev;
        ev.data.ptr = ch;
        ev.events = ty;
        if (epoll_ctl(epollfd_, EPOLL_CTL_ADD, ch->fd(), &ev) == -1) {
            std::cerr << "in inza::Epoll: insert event " << ch->fd() << " err " << strerror(errno) << std::endl; 
        }
    }

    void Epoll::undate(Channel* channel) {
        
        if (channel->inEpoll()) {
            epoll_event ev;
            ev.events = channel->events();
            ev.data.ptr = channel;
            if (epoll_ctl(epollfd_, EPOLL_CTL_MOD, channel->fd(), &ev) < 0) {
                std::cerr << "in inza::Epoll: undate modify event " << channel->fd() << " err " << strerror(errno) << std::endl; 
                exit(-1);
            }
        } else {
            insert(channel, channel->events());
            channel->setInEpoll();
        }
    }

    void Epoll::erase(Channel* ch) {
        if (ch->inEpoll()) {
            if (epoll_ctl(epollfd_, EPOLL_CTL_DEL, ch->fd(), nullptr) == -1) {
                std::cerr << "Epoll::erase(): remove channel from epoll err: " << strerror(errno) << std::endl;
            }
        }
    }
    
    std::vector<inza::Channel*> Epoll::loop(int timeout) {
        std::vector<inza::Channel*> a;

        bzero(events_, sizeof(events_));
        int cnt = epoll_wait(epollfd_, events_, MAX_EVENTS, timeout);

        if (cnt < 0) {
            std::cerr << "in inza::Epoll: epoll_wait() failed err " << strerror(errno) << std::endl;
            exit(-1);
        } else if (cnt == 0) {
            return a;
        }
        for (int i = 0; i < cnt; i++) {
            Channel* ch = (Channel*)events_[i].data.ptr;
            ch->setRevents(events_[i].events);
            a.emplace_back(ch);
        }
        return a;
    }
}