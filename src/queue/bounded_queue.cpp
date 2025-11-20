#include "queue/bounded_queue.hpp"
#include <mutex>
#include <optional>
#include <utility>

namespace dispatcher::queue {

// здесь ваш код
BoundedQueue::BoundedQueue(int capacity) : capacity_(capacity) {}

BoundedQueue::~BoundedQueue() {
    {
        std::lock_guard lock{mutex_};
        shutdown_ = true;
    }
    not_full_.notify_all();
}

void BoundedQueue::push(std::function<void()> task) {
    std::unique_lock lock{mutex_};
    not_full_.wait(lock, [this]() { return q_.size() < capacity_ || shutdown_; });
    if (shutdown_) {
        return;
    }
    q_.push(std::move(task));
}

std::optional<std::function<void()>> BoundedQueue::try_pop() {
    std::unique_lock lock{mutex_};
    if (q_.empty() || shutdown_) {
        return std::nullopt;
    }
    auto task = std::move(q_.front());
    q_.pop();
    not_full_.notify_one();
    return task;
}

}  // namespace dispatcher::queue