#pragma once

#include <cstdint>

#include "Chicane/Drift.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Drift
    {
        CH_ENUM()
        enum class Direction : std::uint8_t
        {
            Forward,
            Reverse
        };
    }

    CHICANE_DRIFT String toString(Drift::Direction inValue);
}
