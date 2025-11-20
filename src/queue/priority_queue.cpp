#include <algorithm>
#include <mutex>
#include <optional>
#include <print>
#include <ranges>

#include "queue/priority_queue.hpp"

namespace dispatcher::queue {

// здесь ваш код
PriorityQueue::PriorityQueue(const std::map<TaskPriority, QueueOptions> &queue_options) {
    std::ranges::for_each(queue_options, [this](const auto &pair) {
        const auto &[priority, options] = pair;
        if (options.bounded) {
            queues_.emplace(priority, std::make_unique<BoundedQueue>(options.capacity.value_or(100)));
        } else {
            queues_.emplace(priority, std::make_unique<UnboundedQueue>(options.capacity.value_or(100)));
        }
    });
}

PriorityQueue::~PriorityQueue() {
    std::unique_lock lock{mutex_};
    shutdown_ = true;
    not_empty_.notify_all();
}

void PriorityQueue::push(TaskPriority priority, std::function<void()> task) {
    // выкинет exception, если не была инициализирована очередь для типа priority
    queues_.at(priority)->push(std::move(task));
    not_empty_.notify_one();
}

std::optional<std::function<void()>> PriorityQueue::pop() {
    std::unique_lock<std::mutex> lock(mutex_);
    while (!shutdown_) {
        for (auto const &[priority, queue] : queues_) {
            if (auto task = queue->try_pop(); task.has_value()) {
                return task;
            }
        }
        not_empty_.wait(lock);
    }
    return std::nullopt;
}

void PriorityQueue::shutdown() {
    std::unique_lock lock{mutex_};
    shutdown_ = true;
    not_empty_.notify_all();
}

}  // namespace dispatcher::queue