#ifndef EVOCATION_ENGINE_THREAD_POOL_HPP
#define EVOCATION_ENGINE_THREAD_POOL_HPP

#include "job.hpp"
#include "3rd/concurrentqueue.h"

#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <list>

#include <sstream>

#define THREAD_POOL_WORKER_DEBUG 1

class ThreadPool
{
public:
    struct Worker
    {
        ThreadPool* owner = nullptr;
        std::thread thread;

        std::mutex mutex;
        std::condition_variable cv;

        std::atomic<bool> shutdown_flag{false};
        std::atomic<bool> idle{true};

        void operator()()
        {
            while (true)
            {
                IJob* j;

                if (owner && owner->_queue && owner->_queue->try_dequeue(j))
                {
                    idle = false;
                    if (j)
                        (*j)();
                    idle = true;

                    if (owner)
                        owner->check_all_done();
                    continue;
                }

                // waiting for new tasks or completion

                std::unique_lock<std::mutex> lock(mutex);
                cv.wait(lock, [this]()
                {
                    return shutdown_flag.load() || (owner && owner->_queue && owner->_queue->size_approx() > 0);
                });
                if (shutdown_flag.load())
                    break;
            }
            // print_line("Worker::operator() OUT");
        }

        void wake() { cv.notify_one(); }

        void shutdown()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                shutdown_flag = true;
            }
            cv.notify_one();
        }

        void join()
        {
            if(thread.joinable())
                thread.join();
        }

        /*! @brief Waits until the worker becomes free */
        void wait()
        {
            while (!idle.load())
                std::this_thread::sleep_for(std::chrono::microseconds(50));
        }
    };

private:
    moodycamel::ConcurrentQueue<IJob*>* _queue = nullptr; // ← добавлено безопасное инициализирование

    std::mutex _done_mutex;
    std::condition_variable _done_cv;

    std::atomic<bool> _shutdown{false};

public:
    std::list<std::unique_ptr<Worker>> Workers;

    ThreadPool() = default;

    ~ThreadPool() { shutdown(); }

public:
    void set_queue(moodycamel::ConcurrentQueue<IJob*>* q)
    {
        {
            std::lock_guard<std::mutex> lock(_done_mutex);
            _queue = q;
        }
        wake_all();
    }

    void create_workers(size_t num)
    {
        for(size_t i = 0; i < num; ++i)
            create_worker();
    }

    void create_worker()
    {
        Workers.emplace_back(std::make_unique<Worker>());
        Worker* wptr = Workers.back().get();
        wptr->owner = this;
        wptr->thread = std::thread([wptr]()
        {
            (*wptr)();
        });
    }

    /*! @brief Wakes up all workers to process new tasks */
    void wake_all()
    {
        for(auto& w : Workers)
            w->wake();
    }

    /*! @brief Wait for all threads when it's will done the job */
    void wait_all()
    {
        std::unique_lock<std::mutex> lock(_done_mutex);
        _done_cv.wait(lock, [this]()
        {
            if(!_queue)
                return true;
            if(_queue->size_approx() > 0)
                return false;

            for(auto& w : Workers)
                if(!w->idle.load())
                    return false;

            return true;
        });
    }

    /*! @brief Checks if the job is finished and notifies _done_cv */
    void check_all_done()
    {
        std::lock_guard<std::mutex> lock(_done_mutex);
        if(!_queue)
        {
            _done_cv.notify_all();
            return;
        }

        bool const done = (_queue->size_approx() == 0);
        if(done)
        {
            for(auto& w : Workers)
                if(!w->idle.load())
                    return;
            _done_cv.notify_all();
        }
    }

    /*! @brief Terminate all therads. */
    void shutdown()
    {
        _shutdown = true;
        for(auto& w : Workers)
            w->shutdown();
        wake_all();
        for(auto& w : Workers)
            w->join();
        Workers.clear();
    }
};

#undef THREAD_POOL_WORKER_DEBUG
#endif // EVOCATION_ENGINE_THREAD_POOL_HPP
