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
        enum class Loop : std::uint8_t
        {
            Once,
            Repeat,
            PingPong
        };
    }

    CHICANE_DRIFT String toString(Drift::Loop inValue);
}
