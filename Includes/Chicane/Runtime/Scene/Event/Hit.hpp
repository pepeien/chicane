#pragma once

#include <cstdint>

#include "Chicane/Runtime/Scene/Event.hpp"

namespace Chicane
{
    struct SceneEventHit
    {
    public:
        std::uint64_t token = 0;
        SceneEvent    event = {};
    };
}
