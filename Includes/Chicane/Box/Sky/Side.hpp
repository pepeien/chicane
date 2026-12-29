#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class SkySide : std::uint8_t
        {
            Right, // X+
            Left,  // X-
            Front, // Y+
            Back,  // Y-
            Up,    // Z+
            Down   // Z-
        };
    }

    CHICANE_BOX String toString(Box::SkySide inValue);
}
