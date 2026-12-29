#pragma once

#include <cstdint>

#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class AnimationLoop : std::uint8_t
        {
            Once,
            Repeat,
            PingPong
        };
    }

    CHICANE_BOX String toString(Box::AnimationLoop inValue);
}
