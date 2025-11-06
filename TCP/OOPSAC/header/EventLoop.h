#pragma once
#include <functional>
#include <memory>
#include <queue>
#include <mutex>
#include <sys/eventfd.h>
#include <map>
#include <atomic>
#include "Connection.h"
#include "Epoll.h"

namespace inza {
class Connection;
using spConnection = std::shared_ptr<inza::Connection>;
class EventLoop { //这是在Epoll之上再次封装一层的类
private:
    std::unique_ptr<Epoll> ep_;             // 一个事件循环只对应一个epoll 一个epoll属于一个事件循环
    std::function<void(EventLoop*)> timeoutcallback_; //事件循环等待超时
    std::queue<std::function<void()>> taskq_;
    std::mutex mutex_;
    pid_t threadid_;
    int wakeupfd_;                          // 在有IO操作的时候，将IO操作交给IO线程，并激活这个fd
    std::shared_ptr<Channel> wakeupchannel_;// 在有IO操作的时候，将IO操作交给IO线程，并激活这个fd
    constexpr static int TIMEOUT = -1;
    int timefd_;                            // 定时器fd
    std::unique_ptr<Channel> timerchannel_; // 定时器对应channel
    bool ismainloop_;                       // true表示主事件循环 false表示从事件循环
    std::map<int, spConnection> conn_;
    std::mutex connmutex_;
    std::function<void(int)> conntimeoutcb_;  
    int timetvl_;                           // 查看是否超时的间隔
    int timeout_;                           // connection超时秒数
    std::atomic_bool stop_;                 // 控制是否停止
    /**
     * 在事件循环中增加map用来保存connection
     * 当闹钟响了，遍历map，判断每个connection是否超时
     * 如果超时，就删除该connection
     * 别忘了从tcpserver中删除对应的connection
     * conn_可能被主线程和该loop所属的子线程访问，要加锁  Server的conns_也要加锁
     */
public:
    EventLoop(bool ismainloop, int timetvl = 30, int timeout = 80);            // 构造函数中创建epoll
    ~EventLoop();           // 析构epoll

    void run();             // 开始事件循环
    void stop();

    Epoll* ep();            // 返回ep_
    void undate(inza::Channel* channel);
    void erase(Channel* ch);
    void setTimeoutCallback(std::function<void(EventLoop*)> func);
    bool isInThread();
    void pushTaskInQueue(std::function<void()>);         // 将任务放入等待队列中
    void wakeUp();          // 唤醒事件循环
    void handleWakeUp();    // 处理唤醒后的事件
    void handleTimer();     // 处理定时器事件

    void addConnection(spConnection connection);
    void eraseConnection(spConnection connection);
    void setConnectionTimeoutCallback(std::function<void(int)> func);
};
}