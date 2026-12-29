#pragma once

#include <cstdint>

#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class ChannelPath : std::uint8_t
        {
            Translation,
            Rotation,
            Scale
        };
    }

    CHICANE_BOX String toString(Box::ChannelPath inValue);
}
