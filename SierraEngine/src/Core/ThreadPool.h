//
// Created by Nikolay Kanchevski on 18.02.24.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "API.h"

namespace SierraEngine
{

    struct ThreadPoolCreateInfo
    {
        u32 maxThreadCount = 0;
    };

    class SIERRA_ENGINE_API ThreadPool final
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        using Task = std::function<void()>;

        /* --- CONSTRUCTORS --- */
        explicit ThreadPool(const ThreadPoolCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] u32 GetThreadCount() const { return static_cast<u32>(threads.size()); }
        [[nodiscard]] bool IsPaused() const { return paused; }

        [[nodiscard]] u32 GetQueuedTaskCount() const { const std::lock_guard taskLock(taskMutex); return static_cast<u32>(taskQueue.size()); }
        [[nodiscard]] u32 GetRunningTaskCount() const { const std::lock_guard taskLock(taskMutex); return totalTaskCount - static_cast<u32>(taskQueue.size()); }
        [[nodiscard]] u32 GetTotalTaskCount() const { return totalTaskCount; }

        /* --- POLLING METHODS --- */
        void Pause();
        void Resume();
        void WaitForTasks();

        template<typename T, typename... Args>
        void PushTask(T&& task, Args&&... args)
        {
            // Insert task into queue
            {
                const Task taskFunction = [task = std::forward<T>(task), ...args = std::forward<Args>(args)]() mutable -> void { std::invoke(task, args...); };
                const std::lock_guard taskLock(taskMutex);
                taskQueue.push(taskFunction);
            }

            // Increment task count (safe, since on main thread)
            ++totalTaskCount;
            taskAvailable.notify_one();
        }

        template<typename T, typename... Args, typename R = std::invoke_result_t<std::decay_t<T>, std::decay_t<Args>...>>
        [[nodiscard]] std::future<R> Submit(T&& task, Args&&... args)
        {
            // Create a promise task
            std::function<R()> taskFunction = [task = std::forward<T>(task), ...args = std::forward<Args>(args)]() mutable -> R { return std::invoke(task, args...); };
            std::shared_ptr<std::promise<R>> promise = std::make_shared<std::promise<R>>();

            // Push task and hand its return value to the promise
            PushTask([taskFunction, promise]
            {
                if constexpr (std::is_void_v<R>)
                {
                    std::invoke(taskFunction);
                    promise->set_value();
                }
                else
                {
                    promise->set_value(std::invoke(taskFunction));
                }
            });

            return promise->get_future();
        }

        /* --- COPY SEMANTICS --- */
        ThreadPool(const ThreadPool&) = delete;
        ThreadPool& operator=(const ThreadPool&) = delete;

        /* --- DESTRUCTOR --- */
        ~ThreadPool();

    private:
        std::vector<std::thread> threads = { };
        std::atomic<bool> paused = false;
        std::atomic<bool> running = false;
        std::atomic<bool> waiting = false;

        std::queue<Task> taskQueue = { };
        std::atomic<u32> totalTaskCount = 0;

        mutable std::mutex taskMutex = { };
        std::condition_variable taskAvailable = { };
        std::condition_variable taskCompleted = { };

        void ThreadLoop();

    };

}
