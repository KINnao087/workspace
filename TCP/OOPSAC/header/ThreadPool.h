#pragma once
#include <thread>
#include <vector>
#include <queue>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <string>

namespace inza {
    // 只能用来处理不同的任务(不共享同一个资源)
enum ThreadType {WORK = 1, IO = 0};
inline const char* threadTypeString(ThreadType& ty);
class ThreadPool {
    std::vector<std::thread> threads_;              // 线程
    std::queue<std::function<void()>> taskq_;       // 任务队列  
    std::mutex mutex_;                              // 任务同步用的互斥锁
    std::condition_variable condition_;             // 同步的条件变量
    std::atomic_bool stop_;                         // 析构中将stop设置为true来让所有线程退出
    ThreadType type_;                               // WORK = 1 or IO = 0   
public:
    ThreadPool(size_t threadcnt, ThreadType ty);
    ~ThreadPool();
    void pushTask(std::function<void()> task);
    size_t size();              
    void stop();                        
};
}