#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM()
        enum class DockSide : std::uint8_t
        {
            Fill,
            Float,
            Left,
            Right,
            Top,
            Bottom
        };
    }

    CHICANE_GRID String toString(Grid::DockSide inValue);
}
