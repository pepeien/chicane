#pragma once

#include <atomic>
#include <functional>

#include "Chicane/Core.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    template <typename T = void*>
    struct EventSubscriptionState
    {
    public:
        std::atomic<bool>                  bIsCompleted {false};
        std::function<void(T)>             next         = nullptr;
        std::function<void(const String&)> error        = nullptr;
        std::function<void()>              complete     = nullptr;
    };
}
