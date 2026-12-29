#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class InstructorState : std::uint8_t
    {
        Idle,
        Move,
        Patrol
    };

    CHICANE_RUNTIME String toString(InstructorState inValue);
}
