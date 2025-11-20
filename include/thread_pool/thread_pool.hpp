#pragma once

#include <thread>
#include <vector>

#include "queue/priority_queue.hpp"

namespace dispatcher::thread_pool {

class ThreadPool {
    // здесь ваш код
    std::vector<std::jthread> threads_;
    std::shared_ptr<queue::PriorityQueue> queue_;

public:
    ThreadPool(std::shared_ptr<queue::PriorityQueue> queue, size_t threads_count);
    ~ThreadPool();

private:
    void Run();
};

}  // namespace dispatcher::thread_pool
