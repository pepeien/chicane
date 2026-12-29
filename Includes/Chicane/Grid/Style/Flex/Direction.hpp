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
        enum class StyleFlexDirection : std::uint8_t
        {
            Column,
            Row
        };
    }

    CHICANE_GRID String toString(Grid::StyleFlexDirection inValue);
}
