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
        enum class StyleFlexWrap : std::uint8_t
        {
            NoWrap,
            Wrap
        };
    }

    CHICANE_GRID String toString(Grid::StyleFlexWrap inValue);
}
