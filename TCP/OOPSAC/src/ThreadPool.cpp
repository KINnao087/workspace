#include <sys/syscall.h>
#include <unistd.h>
#include <stdio.h>
#include "ThreadPool.h"
// class ThreadPool {
//     std::vector<std::thread> threads_;              // 线程
//     std::queue<std::function<void()>> taskq_;       // 任务队列
//     std::mutex mutex_;                              // 任务同步用的互斥锁
//     std::condition_variable condition_;             // 同步的条件变量
//     std::atomic_bool stop_;                         // 析构中将stop设置为true来让所有线程退出
// public:
//     ThreadPool(size_t threadcnt);
//     void addTask(std::function<void()> task);
//     ~ThreadPool;
// };
namespace inza {
inline const char* threadTypeString(ThreadType& ty) {
    return (ty == ThreadType::IO ? "IO" : "WORK");
}

ThreadPool::ThreadPool(size_t threadcnt, ThreadType ty) : stop_(false), type_(ty) {
    for (size_t i = 0; i < threadcnt; i++) {
        threads_.emplace_back([this]() -> void {
            printf("create thread: (%ld), type: %s\n", syscall(SYS_gettid), threadTypeString(this->type_));

            while (!stop_) {
                std::function<void()> tsk;
                {// lock scope begin //////////////////
                    std::unique_lock<std::mutex> lock(mutex_);
                    this->condition_.wait(lock, [this]() -> bool {   // wait传入锁（lock）是因为要在等待的时候释放锁。防止死锁。同时，传入的锁必须是锁上的状态，如果没有拿到锁就wait会报错
                        return ((this->stop_ == true) || (!this->taskq_.empty())); // 在其他线程通知了该线程之后，该线程会判断lambda中的真假
                    });

                    if (stop_ && this->taskq_.empty()) return;

                    tsk = std::move(this->taskq_.front()); // use std::move to avoid copying  
                    this->taskq_.pop();
                }// lock scope end //////////////////
                // printf("thread is: (%ld), type: %s\n", syscall(SYS_gettid), threadTypeString(this->type_));
                tsk();
            }
        });
    }
}
ThreadPool::~ThreadPool() {
    stop();
}

// 增加一个任务
void ThreadPool::pushTask(std::function<void()> task) {
    // 这是个生产者消费者模型
    { // lock scope begin
        std::lock_guard<std::mutex> lock(mutex_);
        taskq_.emplace(task);
    } // lock scope end

    condition_.notify_one();
}

size_t ThreadPool::size() {
    return threads_.size();    
}

void ThreadPool::stop() {
    if (stop_) return;
    stop_ = true;
    condition_.notify_all();
    for (auto& e : threads_) {
        e.join();
    }
}                        
}