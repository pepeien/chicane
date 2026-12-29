#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM()
        enum class Position : std::uint8_t
        {
            Relative = 0,
            Absolute
        };
    }

    CHICANE_GRID String toString(Grid::Position inValue);
}
