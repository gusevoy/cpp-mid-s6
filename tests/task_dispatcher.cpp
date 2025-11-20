#include <gtest/gtest.h>

#include "queue/queue.hpp"
#include "task_dispatcher.hpp"

// здесь ваш код

using namespace dispatcher;
using namespace dispatcher::queue;
using namespace std::chrono_literals;

TEST(TaskDispatcherTest, ConstructorDestructorCheck) {
    EXPECT_NO_THROW(TaskDispatcher dispatcher{});
    EXPECT_NO_THROW(TaskDispatcher dispatcher{4});

    std::map<TaskPriority, QueueOptions> custom_options = {{TaskPriority::High, {true, 500}},
                                                           {TaskPriority::Normal, {false}}};
    EXPECT_NO_THROW(TaskDispatcher dispatcher(2, custom_options));
}

TEST(TaskDispatcherTest, ExecuteSimpleTaskCheck) {
    TaskDispatcher dispatcher(2);
    std::atomic<bool> task_executed{false};

    auto task = [&task_executed]() { task_executed = true; };
    dispatcher.schedule(TaskPriority::Normal, task);
    std::this_thread::sleep_for(100ms);
    EXPECT_TRUE(task_executed);
}

TEST(TaskDispatcherTest, ExecuteMultipleTasksCheck) {
    TaskDispatcher dispatcher(4);
    std::atomic<int> counter{0};
    const int task_count = 10;

    for (int i = 0; i < task_count; ++i) {
        dispatcher.schedule(TaskPriority::Normal, [&counter]() { ++counter; });
    }
    std::this_thread::sleep_for(100ms);
    EXPECT_EQ(counter, task_count);
}

TEST(TaskDispatcherTest, TaskWithExceptionCheck) {
    TaskDispatcher dispatcher(2);
    std::atomic<bool> task_executed{false};

    auto throwing_task = [&task_executed]() {
        task_executed = true;
        throw std::runtime_error("Task exception");
    };

    EXPECT_NO_THROW(dispatcher.schedule(TaskPriority::Normal, throwing_task));

    std::this_thread::sleep_for(100ms);
    EXPECT_TRUE(task_executed);
}

TEST(TaskDispatcherTest, ConcurrentTaskSchedulingCheck) {
    TaskDispatcher dispatcher(4);
    std::atomic<int> counter{0};
    const int threads_count = 10;
    const int tasks_per_thread = 10;

    std::vector<std::thread> threads;
    for (int i = 0; i < threads_count; ++i) {
        threads.emplace_back([&dispatcher, &counter]() {
            for (int j = 0; j < tasks_per_thread; ++j) {
                dispatcher.schedule(TaskPriority::Normal, [&counter]() { ++counter; });
            }
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }
    std::this_thread::sleep_for(200ms);
    EXPECT_EQ(counter, threads_count * tasks_per_thread);
}

TEST(TaskDispatcherTest, MixedPrioritiesExecutionCheck) {
    constexpr int task_count = 5;
    TaskDispatcher dispatcher(1);

    std::vector<int> execution_order;
    std::mutex order_mutex;

    for (int i = 0; i < task_count; ++i) {
        TaskPriority priority = (i % 2 == 0) ? TaskPriority::High : TaskPriority::Normal;
        dispatcher.schedule(priority, [i, &execution_order, &order_mutex]() {
            std::lock_guard lock(order_mutex);
            execution_order.push_back(i);
        });
    }

    std::this_thread::sleep_for(200ms);

    std::lock_guard lock(order_mutex);
    EXPECT_EQ(execution_order.size(), task_count);

    for (size_t i = 0; i < execution_order.size(); ++i) {
        if (i < 3) {  // Первые задачи должны быть High priority
            EXPECT_EQ(execution_order[i] % 2, 0);
        }
    }
}

TEST(TaskDispatcherTest, PerformanceTest) {
    constexpr int task_count = 1000;
    TaskDispatcher dispatcher(std::thread::hardware_concurrency());

    std::atomic<int> counter{0};
    auto start_time = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < task_count; ++i) {
        dispatcher.schedule(TaskPriority::Normal, [&counter]() {
            ++counter;
            std::this_thread::sleep_for(1ms);
        });
    }

    while (counter < task_count) {
        std::this_thread::sleep_for(10ms);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    EXPECT_EQ(counter, task_count);
    // Время должно быть значительно меньше чем task_count * 1ms
    EXPECT_LT(duration.count(), task_count);
}