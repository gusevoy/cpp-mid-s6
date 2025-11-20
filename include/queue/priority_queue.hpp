#pragma once
#include "queue/queue.hpp"
#include "types.hpp"

#include <atomic>
#include <map>
#include <memory>
#include <optional>

namespace dispatcher::queue {

class PriorityQueue {
    // здесь ваш код
    std::map<TaskPriority, std::unique_ptr<IQueue>> queues_;
    std::atomic<size_t> task_count_{0};
    std::atomic<bool> shutdown_{false};

public:
    // explicit PriorityQueue(?);
    explicit PriorityQueue(const std::map<TaskPriority, QueueOptions> &options);

    void push(TaskPriority priority, std::function<void()> task);

    // block on pop until shutdown is called
    // after that return std::nullopt on empty queue
    std::optional<std::function<void()>> pop();

    void shutdown();

    ~PriorityQueue();
};

}  // namespace dispatcher::queue