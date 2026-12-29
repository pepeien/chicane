#pragma once

#include <cstdint>

#include "Chicane/Core.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class WindowCursor : std::uint8_t
    {
        Default,
        Pointer,
        Text,
        Crosshair,
        Move,
        NotAllowed,
        Wait,
        Progress,
        Grab,
        Grabbing,
        NsResize,
        EwResize,
        NeswResize,
        NwseResize,
        None,
        Count
    };

    CHICANE_CORE String toString(WindowCursor inValue);
}
