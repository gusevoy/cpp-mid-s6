#include <algorithm>
#include <gtest/gtest.h>
#include <ranges>
#include <thread>

#include "queue/bounded_queue.hpp"

// здесь ваш код
using namespace dispatcher::queue;

namespace {

void task() {}

}  // namespace

TEST(BoundedQueueTest, EmptyCheck) {
    auto q = BoundedQueue{10};
    EXPECT_FALSE(q.try_pop());
    EXPECT_NO_THROW(q.push(task));
    EXPECT_TRUE(q.try_pop().has_value());
}

TEST(BoundedQueueTest, OverflowCheck) {
    const int capacity = 3;
    const int overflow = 3;
    auto q = BoundedQueue{capacity};

    std::jthread thread([&q, capacity]() {
        std::ranges::for_each(std::views::iota(0, capacity + overflow), [&q](int) { q.push(task); });
    });
    int got_results = 0;
    while (got_results < capacity + overflow) {
        if (q.try_pop().has_value()) {
            ++got_results;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    EXPECT_EQ(got_results, capacity + overflow);
}

TEST(BoundedQueueTest, LoadCheck) {
    const int capacity = 2;  // 100;
    auto q = BoundedQueue{capacity};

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