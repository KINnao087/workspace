#pragma once
#include <vector>
#include <sys/epoll.h>
#include <cstdint>

namespace inza
{
    class Channel;
    class Epoll
    {
    private:
        static const int MAX_EVENTS = 1 << 13;
        int epollfd_ = -1;
        epoll_event events_[MAX_EVENTS];

    public:
        Epoll();
        ~Epoll();

        void insert(Channel* ch, uint32_t ty);
        void undate(Channel *ch);               // 更新/插入 channel
        void modify(Channel* ch, uint32_t ty);                          // 改事件
        void erase(Channel* ch);                                        // 删除事件
        std::vector<Channel *> loop(int timeout = -1); // 运行epoll_wait

        /**
        常用事件
            EPOLLIN：           可读
            EPOLLOUT：          可写
            EPOLLRDHUP：        对端半关闭（对端发 FIN 或 shutdown(SHUT_WR)）
            EPOLLPRI：          有“紧急/带外”数据（如 TCP OOB）

        错误/挂断（无需显式监听也会报告）
            EPOLLERR：          发生错误（通常需要 getsockopt(SO_ERROR) 读取错误）
            EPOLLHUP：          挂断（多为对端关闭或本端写端被关闭）

        触发与一次性
            EPOLLET：           边沿触发（ET），配合非阻塞并读/写到 EAGAIN
            EPOLLONESHOT：      一次性触发，处理后需 epoll_ctl(…, MOD, …) 重新武装

        系统/电源相关与惊群控制
            EPOLLWAKEUP：       唤醒系统防休眠（需要 CAP_SYS_ADMIN；Android 常见）
            EPOLLEXCLUSIVE：    独占唤醒，缓解惊群（仅用于 EPOLL_CTL_ADD；不能与 EPOLLET/EPOLLONESHOT 叠加；典型用于监听 socket）
         *
        */
    };
}