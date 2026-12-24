#pragma once

#include "ThreadRegistry.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace Noble {

class ThreadPool {
public:
    explicit ThreadPool(const std::size_t threadCount) {
        running.store(true);

        queues.resize(threadCount);
        queueMutexes.resize(threadCount);

        for (auto& queueMutex : queueMutexes) {
            queueMutex = std::make_unique<std::mutex>();
        }

        workerThreads.reserve(threadCount);

        for (std::size_t i = 0; i < threadCount; i++) {
            workerThreads.emplace_back([this, i] { workerLoop(i); });
        }
    }

    ~ThreadPool() {
        running.store(false, std::memory_order_release);

        {
            std::lock_guard lock(waitMutex);
        }

        condition.notify_all();

        for (auto& thread : workerThreads) {
            if (thread.joinable()) {
                thread.join();
            }
        }
    }

    template<typename Function, typename... Args>
    auto enqueue(Function&& func, Args&&... args) {
        using ReturnType = std::invoke_result_t<Function, Args...>;

        auto task = std::make_shared<std::packaged_task<ReturnType()>>(
            [f = std::forward<Function>(func), ... a = std::forward<Args>(args)]() mutable {
                return f(a...);
            }
        );

        std::future<ReturnType> taskResult = task->get_future();

        {
            // Round-robin push to queues to reduce contention
            const std::size_t queueIndex = nextQueue.fetch_add(1, std::memory_order_relaxed) % queues.size();

            std::lock_guard lock(*queueMutexes[queueIndex]);
            queues[queueIndex].emplace_back([task] { (*task)(); });
        }

        pending.fetch_add(1, std::memory_order_release);

        {
            std::lock_guard lock(waitMutex);
        }

        condition.notify_one();

        return taskResult;
    }

private:
    void workerLoop(const std::size_t queueIndex) {
        ThreadScope scope("ThreadPool Worker " + std::to_string(queueIndex));

        std::mt19937 rng(std::random_device{}());

        while (running.load(std::memory_order_acquire)) {
            std::function<void()> task;

            // Fetch tasks in current thread
            {
                // Acquire the mutex to safely access the thread's tasks queue
                std::lock_guard lock(*queueMutexes[queueIndex]);

                // Pop the most recent task off the queue
                if (!queues[queueIndex].empty()) {
                    task = std::move(queues[queueIndex].back());
                    queues[queueIndex].pop_back();
                }
            }

            // If the current thread has no task to process
            if (!task) {

                const std::size_t queuesCount = queues.size();

                if (queuesCount > 1) {
                    const std::size_t first = rng() % (queuesCount - 1);

                    for (std::size_t i = 0; i < queuesCount - 1 && !task; i++) {

                        const auto victim = (queueIndex + 1 + (first + i) % (queuesCount - 1)) % queuesCount;

                        std::lock_guard lock(*queueMutexes[victim]);

                        // Found a valid victim, steal its oldest task
                        if (!queues[victim].empty()) {
                            task = std::move(queues[victim].front());
                            queues[victim].pop_front();
                            break;
                        }
                    }
                }
            }

            // Execute the task or wait
            if (task) {
                pending.fetch_sub(1, std::memory_order_relaxed);
                task();

            } else {
                std::unique_lock lock(waitMutex);
                condition.wait(lock, [this] { return !running || pending.load(std::memory_order_acquire) > 0; });
            }
        }
    }

    std::vector<std::thread> workerThreads;

    std::vector<std::deque<std::function<void()>>> queues;
    std::vector<std::unique_ptr<std::mutex>>       queueMutexes;

    std::mutex              waitMutex;
    std::condition_variable condition;

    std::atomic<bool> running{false};

    std::atomic<std::size_t> nextQueue{0};

    std::atomic<std::int32_t> pending{0};
};

} // namespace Noble
