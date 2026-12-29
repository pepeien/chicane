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
        enum class InputRangeSliderDrag : std::uint8_t
        {
            None,
            Low,
            High,
            Span
        };
    }

    CHICANE_GRID String toString(Grid::InputRangeSliderDrag inValue);
}
