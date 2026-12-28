#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class SizeDirection : std::uint8_t
        {
            Vertical,
            Horizontal
        };
    }

    CHICANE_GRID String toString(Grid::SizeDirection inValue);
}
