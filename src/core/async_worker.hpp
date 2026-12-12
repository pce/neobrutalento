
#pragma once
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

template <typename ResultT>
class AsyncWorkerPool {
public:
    using TaskFn = std::move_only_function<ResultT()>;

    AsyncWorkerPool() = default;
    ~AsyncWorkerPool() { stop(); }

    AsyncWorkerPool(const AsyncWorkerPool&) = delete;
    AsyncWorkerPool& operator=(const AsyncWorkerPool&) = delete;

    void start(size_t thread_count = 1) {
        if (!workers_.empty()) return;
        thread_count = std::max<size_t>(thread_count, 1);
        workers_.reserve(thread_count);
        for (size_t i = 0; i < thread_count; ++i) {
            workers_.emplace_back([this](std::stop_token st) { worker_loop(st); });
        }
    }

    void stop() {
        for (auto& w : workers_) {
            w.request_stop();
        }
        cv_.notify_all();
        workers_.clear(); // std::jthread joins on destruction
    }

    // Enqueues a background CPU job returning `ResultT`
    void enqueue(TaskFn task) {
        {
            std::lock_guard lock(in_mutex_);
            pending_.push_back(std::move(task));
        }
        cv_.notify_one();
    }

    // Main-thread drain: invokes `handler(ResultT&&)` for up to `max_per_frame` finished jobs
    template <typename HandlerFn>
    size_t drain(HandlerFn&& handler, size_t max_per_frame = 4) {
        std::vector<ResultT> ready;
        {
            std::lock_guard lock(out_mutex_);
            if (completed_.empty()) return 0;

            const size_t n = std::min(completed_.size(), max_per_frame);
            ready.reserve(n);
            for (size_t i = 0; i < n; ++i) {
                ready.push_back(std::move(completed_[i]));
            }
            completed_.erase(completed_.begin(),
                             completed_.begin() + static_cast<std::ptrdiff_t>(n));
        }

        for (auto& item : ready) {
            handler(std::move(item));
        }
        return ready.size();
    }

    [[nodiscard]] size_t pending_count() const {
        std::lock_guard lock(in_mutex_);
        return pending_.size();
    }

    [[nodiscard]] size_t completed_count() const {
        std::lock_guard lock(out_mutex_);
        return completed_.size();
    }

private:
    void worker_loop(std::stop_token st) {
        while (!st.stop_requested()) {
            TaskFn task;
            {
                std::unique_lock lock(in_mutex_);
                cv_.wait(lock, st, [this] { return !pending_.empty(); });
                if (st.stop_requested() && pending_.empty()) break;
                if (pending_.empty()) continue;

                task = std::move(pending_.front());
                pending_.erase(pending_.begin());
            }

            if (task) {
                ResultT result = task();
                std::lock_guard lock(out_mutex_);
                completed_.push_back(std::move(result));
            }
        }
    }

    std::vector<std::jthread>       workers_;
    mutable std::mutex              in_mutex_;
    std::condition_variable_any     cv_;
    std::vector<TaskFn>             pending_;

    mutable std::mutex              out_mutex_;
    std::vector<ResultT>            completed_;
};