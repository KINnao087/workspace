#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include "tools.h"
#include "Epoll.h"
#include "EventLoop.h"
#include "Channel.h"

namespace inza {

EventLoop::EventLoop(bool ismainloop, int timetvl, int timeout)
: ep_(new Epoll), wakeupfd_(eventfd(0, EFD_NONBLOCK)), wakeupchannel_(new Channel(this, wakeupfd_))
, timefd_(createTimerFd(timetvl)), timerchannel_(new Channel(this, timefd_)), ismainloop_(ismainloop), timetvl_(timetvl), timeout_(timeout), stop_(false)
{
    wakeupchannel_->setReadCallback(std::bind(&EventLoop::handleWakeUp, this)); //在唤醒eventfd之后，channel就执行readcallback
    wakeupchannel_->enableReading();

    timerchannel_->setReadCallback(std::bind(&EventLoop::handleTimer, this));
    timerchannel_->enableReading();
}
EventLoop::~EventLoop() {
}

void EventLoop::run(){
    threadid_ = syscall(SYS_gettid);
    while (!stop_) { // 事件循环
        std::vector<Channel*> a = ep_->loop(TIMEOUT);
        if (a.size() == 0) {
            timeoutcallback_(this);
            continue;
        }
        for (auto& e : a) {
            e->handleEvent();
        }
    }
}
void EventLoop::stop() {
    stop_ = true;
    wakeUp(); // 需要立即唤醒事件循环，否则只有当超时时间到或者epollwait超时的时候才会stop
}


Epoll* EventLoop::ep() {
    return this->ep_.get();
}

void EventLoop::undate(Channel* channel) {
    ep_->undate(channel);
}

void EventLoop::erase(Channel* ch) {
    ep_->erase(ch);
}

void EventLoop::setTimeoutCallback(std::function<void(EventLoop*)> func) {
    timeoutcallback_ = func;
}
// 有锁 /////////////////////
bool EventLoop::isInThread() {
    return threadid_ == syscall(SYS_gettid);
}
// 将任务放入等待队列中
void EventLoop::pushTaskInQueue(std::function<void()> tsk) {
    { // 任务入队
        std::lock_guard<std::mutex> lock(mutex_);
        taskq_.emplace(tsk);
    }

    // 唤醒事件循环
    wakeUp();
}
// 唤醒时间循环
void EventLoop::wakeUp() {
    uint64_t val = 1;
    write(wakeupfd_, &val, sizeof(val));
    // 这里随便向eventfd中写一个东西，就能唤醒Epoll对此fd的监听
}

// 处理事件循环// 有锁 /////////////////////
void EventLoop::handleWakeUp() {
    // printf("EventLoop::handleWakeUp()  current thread id: %ld", syscall(SYS_gettid));
    uint64_t val;
    read(wakeupfd_, &val, sizeof(val));

    std::lock_guard<std::mutex> lock(mutex_);
    // 执行任务队列中的全部任务
    while (taskq_.size()) {
        std::function<void()> f = std::move(taskq_.front());
        taskq_.pop();
        f();
    }
}
// 处理唤醒后的事件// 有锁 ////////////////////
void EventLoop::handleTimer() {
    resetTimerFd(timefd_, timetvl_);
    if (ismainloop_) {
        // std::cout << "EventLoop::handleTimer()  主事件循环的闹钟时间到了" << std::endl;
        // printf("EventLoop::handleTimer()  主事件循环的闹钟时间到了\n");
    } else {
        // std::cout << "EventLoop::handleTimer()  从事件循环的闹钟时间到了" << std::endl;
        // printf("EventLoop::handleTimer()  从事件循环的闹钟时间到了\n");
        Timestamp curtime;
        for (auto iter = conn_.begin(); iter != conn_.end();) {
            if (iter->second->timeout(timeout_)) {
                int fd = iter->second->fd();
                // std::cout << fd << std::endl;
                conntimeoutcb_(fd); // 这一行不要加入下面的锁的范围中，因为server有server的锁
                { // 这里要加锁的原因是 EventLoop::addConnection 并不是子线程运行的，而是主线程运行的，而超时删除是子线程运行的，存在多个线程对conn_的修改
                    std::lock_guard<std::mutex> lg(connmutex_);
                    iter = conn_.erase(iter);
                }
            } else iter++;
        }
    }
}

// 将Connection加入map // 有锁 ////////////////////
void EventLoop::addConnection(spConnection connection) {
    conn_[connection->fd()] = connection;
}
// 有锁 ////////////////////
void EventLoop::eraseConnection(spConnection connection) {
    std::lock_guard<std::mutex> lg(connmutex_);
    conn_.erase(connection->fd());
}

void EventLoop::setConnectionTimeoutCallback(std::function<void(int)> func) {
    conntimeoutcb_ = func;
}


}