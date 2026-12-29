#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class InstanceSystem : std::uint8_t
    {
        UI = 0,
        Physics,
        Scene,
        Render,
        Animation,
        Audio,
        Count
    };

    CHICANE_RUNTIME String toString(InstanceSystem inValue);
}
