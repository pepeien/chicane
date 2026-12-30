#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/Worker/Pool/Parallel.hpp"

#include <algorithm>

namespace Chicane
{
    static thread_local bool g_bIsWorkerPoolParallel = false;

    bool WorkerPoolParallel::sIsWorker()
    {
        return g_bIsWorkerPoolParallel;
    }

    WorkerPoolParallel::~WorkerPoolParallel()
    {
        shutdown();
    }

    void WorkerPoolParallel::run(std::size_t inCount, const Job& inJob)
    {
        if (inCount == 0 || !inJob)
        {
            return;
        }

        if (inCount == 1 || g_bIsWorkerPoolParallel)
        {
            for (std::size_t index = 0; index < inCount; index++)
            {
                inJob(index);
            }

            return;
        }

        // Two scene threads tick effects through this pool. Overlapping batches
        // corrupt particle storage, so a play session and the host cannot run at once.
        std::lock_guard<std::mutex> gate(m_runMutex);

        ensureWorkers();

        std::shared_ptr<WorkerPoolParallelBatch> batch = std::make_shared<WorkerPoolParallelBatch>();
        batch->job                                     = inJob;
        batch->count                                   = inCount;
        batch->remaining                               = inCount;

        bool bSerial = false;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            const bool                  bWorkersEmptyOrShutdown = static_cast<bool>(m_workers.empty() || m_bIsShutdown);

            if (bWorkersEmptyOrShutdown)
            {
                bSerial = true;
            }

            if (!bWorkersEmptyOrShutdown)
            {
                m_batches.push_back(batch);
            }
        }

        if (bSerial)
        {
            for (std::size_t index = 0; index < inCount; index++)
            {
                inJob(index);
            }

            return;
        }

        m_signal.notify_all();

        std::exception_ptr error;
        {
            std::unique_lock<std::mutex> lock(m_mutex);

            batch->done.wait(lock, [&batch]() { return batch->remaining == 0; });

            error = batch->error;
        }

        if (error)
        {
            std::rethrow_exception(error);
        }
    }

    void WorkerPoolParallel::detach(std::function<void()> inJob)
    {
        if (!inJob)
        {
            return;
        }

        const bool bInline = g_bIsWorkerPoolParallel;

        if (bInline)
        {
            inJob();

            return;
        }

        ensureWorkers();

        std::shared_ptr<WorkerPoolParallelBatch> batch = std::make_shared<WorkerPoolParallelBatch>();
        batch->job                                     = [inJob](std::size_t) { inJob(); };
        batch->count                                   = 1;
        batch->remaining                               = 1;

        bool bRunHere = false;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            const bool                  bWorkersEmptyOrShutdown = static_cast<bool>(m_workers.empty() || m_bIsShutdown);

            if (bWorkersEmptyOrShutdown)
            {
                bRunHere = true;
            }

            if (!bWorkersEmptyOrShutdown)
            {
                m_batches.push_back(batch);
            }
        }

        if (bRunHere)
        {
            inJob();

            return;
        }

        m_signal.notify_all();
    }

    void WorkerPoolParallel::shutdown()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_bIsShutdown = true;
        }

        m_signal.notify_all();

        for (std::thread& worker : m_workers)
        {
            if (worker.joinable())
            {
                worker.join();
            }
        }
    }

    void WorkerPoolParallel::ensureWorkers()
    {
        std::lock_guard<std::mutex> lock(m_mutex);

        if (!m_workers.empty() || m_bIsShutdown)
        {
            return;
        }

        unsigned count = std::thread::hardware_concurrency();

        if (count < 1)
        {
            count = 1;
        }

        m_workers.reserve(count);

        for (unsigned index = 0; index < count; index++)
        {
            m_workers.emplace_back(&WorkerPoolParallel::loop, this);
        }
    }

    bool WorkerPoolParallel::hasWork() const
    {
        for (const std::shared_ptr<WorkerPoolParallelBatch>& batch : m_batches)
        {
            if (batch && batch->next < batch->count)
            {
                return true;
            }
        }

        return false;
    }

    void WorkerPoolParallel::loop()
    {
        Tracer::sSetThreadName("Parallel");

        g_bIsWorkerPoolParallel = true;

        while (true)
        {
            std::shared_ptr<WorkerPoolParallelBatch> batch;
            std::size_t                              index = 0;
            std::size_t                              count = 0;
            Job                                      job;

            {
                std::unique_lock<std::mutex> lock(m_mutex);

                m_signal.wait(lock, [this]() { return m_bIsShutdown || hasWork(); });

                if (!hasWork())
                {
                    if (m_bIsShutdown)
                    {
                        return;
                    }

                    continue;
                }

                for (const std::shared_ptr<WorkerPoolParallelBatch>& candidate : m_batches)
                {
                    if (!candidate || candidate->next >= candidate->count)
                    {
                        continue;
                    }

                    const std::size_t workers = std::max<std::size_t>(1, m_workers.size());
                    std::size_t       chunk   = std::max<std::size_t>(1, candidate->count / (workers * 4));
                    chunk                     = std::min<std::size_t>(chunk, 256);

                    batch = candidate;
                    index = batch->next;
                    count = std::min<std::size_t>(batch->count, index + chunk) - index;
                    batch->next += count;
                    job = batch->job;

                    break;
                }
            }

            if (!batch || count == 0)
            {
                continue;
            }

            if (job)
            {
                try
                {
                    CH_TRACER_SCOPE_SLICE("Worker", "Parallel", "Job");

                    for (std::size_t step = 0; step < count; step++)
                    {
                        job(index + step);
                    }
                }
                catch (...)
                {
                    std::lock_guard<std::mutex> lock(m_mutex);

                    if (!batch->error)
                    {
                        batch->error = std::current_exception();
                    }
                }
            }

            {
                std::lock_guard<std::mutex> lock(m_mutex);

                if (batch->remaining > count)
                {
                    batch->remaining -= count;
                }
                else
                {
                    batch->remaining = 0;
                }

                if (batch->remaining == 0)
                {
                    const auto found = std::find(m_batches.begin(), m_batches.end(), batch);

                    if (found != m_batches.end())
                    {
                        m_batches.erase(found);
                    }

                    batch->done.notify_one();
                    m_signal.notify_all();
                }
            }
        }
    }
}
