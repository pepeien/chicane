#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class InstanceState : std::uint8_t
    {
        Idle = 0,
        Playing,
        Paused
    };

    CHICANE_RUNTIME String toString(InstanceState inValue);
}
