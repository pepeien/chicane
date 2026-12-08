#pragma once

#include <cstdint>
#include <functional>

#include "Chicane/Runtime/Scene/Event.hpp"

namespace Chicane
{
    struct SceneEventSlot
    {
    public:
        std::uint64_t                          token    = 0;
        std::function<void(const SceneEvent&)> callback = {};
    };
}
