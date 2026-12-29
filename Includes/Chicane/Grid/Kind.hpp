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
        enum class Kind : std::uint8_t
        {
            Element = 0,
            Text,
            Pool
        };
    }

    CHICANE_GRID String toString(Grid::Kind inValue);
}
