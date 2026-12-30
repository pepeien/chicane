#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/Worker/Pool.hpp"

namespace Chicane
{
    void WorkerPool::sSubmit(Job inJob)
    {
        sInstance().enqueue(std::move(inJob));
    }

    void WorkerPool::sDetach(Job inJob)
    {
        sInstance().m_parallel.detach(std::move(inJob));
    }

    void WorkerPool::sParallel(std::size_t inCount, const WorkerPoolParallel::Job& inJob)
    {
        sInstance().m_parallel.run(inCount, inJob);
    }

    WorkerPool::WorkerPool() = default;

    WorkerPool::~WorkerPool()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_bIsShutdown = true;
        }

        m_signal.notify_all();

        if (m_coordinator.joinable())
        {
            m_coordinator.join();
        }
    }

    void WorkerPool::enqueue(Job inJob)
    {
        if (!inJob)
        {
            return;
        }

        bool bShouldStart = false;
        {
            std::lock_guard<std::mutex> lock(m_mutex);

            if (m_bIsShutdown)
            {
                return;
            }

            m_jobs.push(std::move(inJob));

            if (!m_bIsCoordinator)
            {
                m_bIsCoordinator = true;
                bShouldStart     = true;
            }
        }

        if (bShouldStart)
        {
            m_coordinator = std::thread(&WorkerPool::coordinator, this);
        }

        m_signal.notify_one();
    }

    void WorkerPool::coordinator()
    {
        Tracer::sSetThreadName("Worker Pool");

        while (true)
        {
            Job job;

            {
                std::unique_lock<std::mutex> lock(m_mutex);

                m_signal.wait(lock, [this]() { return m_bIsShutdown || !m_jobs.empty(); });

                if (m_bIsShutdown && m_jobs.empty())
                {
                    return;
                }

                job = std::move(m_jobs.front());

                m_jobs.pop();
            }

            if (!job)
            {
                continue;
            }

            try
            {
                CH_TRACER_SCOPE_SLICE("Worker", "Pool", "Job");

                job();
            }
            catch (...)
            {}
        }
    }
}
