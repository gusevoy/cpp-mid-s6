#include <algorithm>
#include <atomic>
#include <limits>
#include <optional>
#include <ranges>

#include "queue/bounded_queue.hpp"
#include "queue/priority_queue.hpp"
#include "queue/unbounded_queue.hpp"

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

PriorityQueue::~PriorityQueue() { shutdown(); }

void PriorityQueue::push(TaskPriority priority, std::function<void()> task) {
    if (shutdown_.load(std::memory_order_acquire)) {
        return;
    }
    // выкинет exception, если не была инициализирована очередь для типа priority
    queues_.at(priority)->push(std::move(task));
    task_count_.fetch_add(1, std::memory_order_relaxed);
    task_count_.notify_one();
}

std::optional<std::function<void()>> PriorityQueue::pop() {
    while (!shutdown_.load(std::memory_order_relaxed)) {
        for (auto const &[priority, queue] : queues_) {
            if (auto task = queue->try_pop(); task.has_value()) {
                task_count_.fetch_sub(1, std::memory_order_relaxed);
                return task.value();
            }
        }
        task_count_.wait(0, std::memory_order_acquire);
    }

    for (auto const &[priority, queue] : queues_) {
        if (auto task = queue->try_pop(); task.has_value()) {
            task_count_.fetch_sub(1, std::memory_order_relaxed);
            return task.value();
        }
    }

    return std::nullopt;
}

void PriorityQueue::shutdown() {
    // пихаем какое-то большое количество задач, чтобы total_count_.wait() прошел дальше при 0 задач
    task_count_.store(std::numeric_limits<size_t>::max(), std::memory_order_relaxed);
    shutdown_.store(true, std::memory_order_release);
    task_count_.notify_all();
}

}  // namespace dispatcher::queue