#include <algorithm>
#include <ranges>

#include "logger.hpp"
#include "thread_pool/thread_pool.hpp"

namespace dispatcher::thread_pool {

// здесь ваш код
ThreadPool::ThreadPool(std::shared_ptr<queue::PriorityQueue> queue, size_t threads_count) : queue_(std::move(queue)) {
    threads_.reserve(threads_count);
    std::ranges::for_each(std::views::repeat(0u, threads_count),
                          [this](auto) { threads_.emplace_back(&ThreadPool::Run, this); });
}

ThreadPool::~ThreadPool() {
    queue_->shutdown();
    std::ranges::for_each(threads_ | std::views::filter(&std::jthread::joinable), &std::jthread::join);
}

void ThreadPool::Run() {
    while (auto task = queue_->pop()) {
        try {
            std::invoke(task.value());
        } catch (const std::exception &e) {
            Logger::Get().Log(std::format("The Task threw an exception: {}", e.what()));
        }
    }
}

}  // namespace dispatcher::thread_pool