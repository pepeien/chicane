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
        enum class StyleGradientType : std::int32_t
        {
            None   = 0,
            Linear = 1,
            Radial = 2
        };
    }

    CHICANE_GRID String toString(Grid::StyleGradientType inValue);
}
