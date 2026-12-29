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
        enum class FlexDirection : std::uint8_t
        {
            Column = 0,
            Row
        };
    }

    CHICANE_GRID String toString(Grid::FlexDirection inValue);
}
