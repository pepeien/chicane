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
        enum class StyleBorderType : std::uint8_t
        {
            None,
            Solid
        };
    }

    CHICANE_GRID String toString(Grid::StyleBorderType inValue);
}
