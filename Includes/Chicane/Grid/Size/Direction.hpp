#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM()
        enum class SizeDirection : std::uint8_t
        {
            Vertical,
            Horizontal
        };
    }

    CHICANE_GRID String toString(Grid::SizeDirection inValue);
}
