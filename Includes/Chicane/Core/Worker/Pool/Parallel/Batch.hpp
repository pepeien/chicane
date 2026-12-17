#pragma once

#include <condition_variable>
#include <cstddef>
#include <exception>
#include <functional>

#include "Chicane/Core.hpp"

namespace Chicane
{
    struct CHICANE_CORE WorkerPoolParallelBatch
    {
        std::function<void(std::size_t)> job;
        std::size_t                      next      = 0;
        std::size_t                      count     = 0;
        std::size_t                      remaining = 0;
        std::exception_ptr               error;
        std::condition_variable          done;
    };
}
