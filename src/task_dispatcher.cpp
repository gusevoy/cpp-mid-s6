#include "task_dispatcher.hpp"

namespace dispatcher {

// здесь ваш код
TaskDispatcher::TaskDispatcher(size_t thread_count, const std::map<TaskPriority, queue::QueueOptions> &queues_options)
    : queue_{std::make_shared<queue::PriorityQueue>(queues_options)}, thread_pool_{queue_, thread_count} {}

TaskDispatcher::~TaskDispatcher() = default;

void TaskDispatcher::schedule(TaskPriority priority, std::function<void()> task) {
    queue_->push(priority, std::move(task));
}

}  // namespace dispatcher