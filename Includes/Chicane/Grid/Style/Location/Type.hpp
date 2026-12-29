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
        enum class StyleLocationType : std::uint8_t
        {
            Local,
            URL
        };
    }

    CHICANE_GRID String toString(Grid::StyleLocationType inValue);
}
