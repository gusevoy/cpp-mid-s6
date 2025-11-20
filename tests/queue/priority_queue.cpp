#include <algorithm>
#include <gtest/gtest.h>
#include <ranges>
#include <thread>

#include "queue/priority_queue.hpp"
#include "queue/queue.hpp"
#include "types.hpp"

// здесь ваш код
namespace {

void task() {}

}  // namespace

using namespace dispatcher;
using namespace dispatcher::queue;

TEST(PriorityQueueTest, OptionsBoundBoundCheck) {

    auto options =
        std::map<TaskPriority, QueueOptions>{{TaskPriority::High, {true, 10}}, {TaskPriority::Normal, {true, 10}}};
    auto q = PriorityQueue{options};
    EXPECT_NO_THROW(q.push(TaskPriority::Normal, task));
    EXPECT_NO_THROW(q.push(TaskPriority::High, task));
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_NO_THROW(q.shutdown());
    EXPECT_FALSE(q.pop().has_value());
}

TEST(PriorityQueueTest, OptionsUnboundUnboundCheck) {
    auto options =
        std::map<TaskPriority, QueueOptions>{{TaskPriority::High, {false, 10}}, {TaskPriority::Normal, {false, 10}}};
    auto q = PriorityQueue{options};
    EXPECT_NO_THROW(q.push(TaskPriority::Normal, task));
    EXPECT_NO_THROW(q.push(TaskPriority::High, task));
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_NO_THROW(q.shutdown());
    EXPECT_FALSE(q.pop().has_value());
}

TEST(PriorityQueueTest, OptionsUnboundBoundCheck) {
    auto options =
        std::map<TaskPriority, QueueOptions>{{TaskPriority::High, {false, 10}}, {TaskPriority::Normal, {true, 10}}};
    auto q = PriorityQueue{options};
    EXPECT_NO_THROW(q.push(TaskPriority::Normal, task));
    EXPECT_NO_THROW(q.push(TaskPriority::High, task));
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_NO_THROW(q.shutdown());
    EXPECT_FALSE(q.pop().has_value());
}

TEST(PriorityQueueTest, OptionsFailCheck) {
    auto options = std::map<TaskPriority, QueueOptions>{{TaskPriority::High, {false, 10}}};
    auto q = PriorityQueue{options};
    EXPECT_NO_THROW(q.push(TaskPriority::High, task));
    EXPECT_ANY_THROW(q.push(TaskPriority::Normal, task));
}

TEST(PriorityQueueTest, EmptyOptionsFailCheck) {
    auto options = std::map<TaskPriority, QueueOptions>{};
    auto q = PriorityQueue{options};
    EXPECT_ANY_THROW(q.push(TaskPriority::High, task));
}

TEST(PriorityQueueTest, OverflowCheck) {
    const int capacity = 3;
    const int overflow = 3;
    auto options = std::map<TaskPriority, QueueOptions>{{TaskPriority::High, {true, capacity}}};
    auto q = PriorityQueue{options};

    std::jthread pushing_thread([&q, capacity, overflow]() {
        std::ranges::for_each(std::views::iota(0, capacity + overflow),
                              [&q](int) { q.push(TaskPriority::High, task); });
    });
    std::jthread poping_thread([&q, capacity, overflow]() {
        std::ranges::for_each(std::views::iota(0, capacity + overflow),
                              [&q](int) { EXPECT_TRUE(q.pop().has_value()); });
    });
    pushing_thread.join();
    poping_thread.join();
}

TEST(PriorityQueueTest, ShutdownCheck) {
    const int capacity = 2;
    auto options = std::map<TaskPriority, QueueOptions>{{TaskPriority::High, {true, capacity}}};
    auto q = PriorityQueue{options};

    std::ranges::for_each(std::views::iota(0, capacity), [&q](int) { q.push(TaskPriority::High, task); });
    q.shutdown();
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_TRUE(q.pop().has_value());
    EXPECT_FALSE(q.pop().has_value());
}