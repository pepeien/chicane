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
        enum class Overflow : std::uint8_t
        {
            Visible = 0,
            Hidden
        };
    }

    CHICANE_GRID String toString(Grid::Overflow inValue);
}
