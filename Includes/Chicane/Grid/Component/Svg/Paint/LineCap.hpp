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
        enum class SvgLineCap : std::uint8_t
        {
            Butt,
            Round,
            Square
        };
    }

    CHICANE_GRID String toString(Grid::SvgLineCap inValue);
}
