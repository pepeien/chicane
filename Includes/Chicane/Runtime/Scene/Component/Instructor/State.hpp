#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    enum class InstructorState : std::uint8_t
    {
        Idle,
        Move,
        Patrol
    };

    CHICANE_RUNTIME String toString(InstructorState inValue);
}
