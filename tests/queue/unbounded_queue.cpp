#include <algorithm>
#include <gtest/gtest.h>
#include <ranges>
#include <thread>

#include "queue/unbounded_queue.hpp"

// здесь ваш код
using namespace dispatcher::queue;

namespace {

void task() {}

}  // namespace

TEST(UnboundedQueueTest, EmptyCheck) {
    auto q = UnboundedQueue{10};
    EXPECT_FALSE(q.try_pop());
    EXPECT_NO_THROW(q.push(task));
    EXPECT_TRUE(q.try_pop().has_value());
}

TEST(UnboundedQueueTest, OverflowCheck) {
    const int capacity = 3;
    auto q = UnboundedQueue{capacity};

    std::ranges::for_each(std::views::iota(0, capacity + 1), [&q](int) { q.push(task); });
    std::jthread thread([&q]() { q.push(task); });
    std::ranges::for_each(std::views::iota(0, capacity + 1), [&q](int) { EXPECT_TRUE(q.try_pop().has_value()); });
    thread.join();
    EXPECT_TRUE(q.try_pop().has_value());
}

TEST(UnboundedQueueTest, LoadCheck) {
    const int capacity = 100;
    auto q = UnboundedQueue{capacity};

    std::atomic<int> counter{0};

    auto task_for_push = [&]() {
        for (int _ : std::views::iota(0, capacity)) {
            q.push([&counter] { counter.fetch_add(1, std::memory_order_relaxed); });
        }
    };

    auto task_for_pop = [&]() {
        for (int _ : std::views::iota(0, capacity)) {
            while (true) {
                if (auto task = q.try_pop()) {
                    std::invoke(*task);
                    counter.fetch_sub(1, std::memory_order_relaxed);
                    break;
                }
                std::this_thread::yield();
            }
        }
    };

    {
        std::vector<std::jthread> workers{4};
        workers.emplace_back(task_for_pop);
        workers.emplace_back(task_for_pop);
        workers.emplace_back(task_for_push);
        workers.emplace_back(task_for_push);
    }

    EXPECT_EQ(counter, 0);
    EXPECT_FALSE(q.try_pop().has_value());
}