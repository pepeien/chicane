#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Worker/Pool/Parallel/Batch.hpp"

namespace Chicane
{
    class CHICANE_CORE WorkerPoolParallel
    {
    public:
        using Job = std::function<void(std::size_t)>;

    public:
        static bool sIsWorker();

    public:
        WorkerPoolParallel() = default;
        ~WorkerPoolParallel();

    public:
        void run(std::size_t inCount, const Job& inJob);
        void detach(std::function<void()> inJob);

    private:
        bool hasWork() const;
        void shutdown();
        void ensureWorkers();
        void loop();

    private:
        bool                                                 m_bIsShutdown = false;
        std::mutex                                           m_runMutex;
        std::mutex                                           m_mutex;
        std::condition_variable                              m_signal;
        std::deque<std::shared_ptr<WorkerPoolParallelBatch>> m_batches;
        std::vector<std::thread>                             m_workers;
    };
}
