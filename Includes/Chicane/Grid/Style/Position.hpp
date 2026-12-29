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
        enum class StylePosition : std::uint8_t
        {
            Absolute, // Out of flow; origin is the nearest positioned ancestor, else the root
            Relative  // In flow; also a containing block when explicitly set
        };
    }

    CHICANE_GRID String toString(Grid::StylePosition inValue);
}
