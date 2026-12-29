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
        enum class WatchSlot : std::uint8_t
        {
            Text = 0,
            Attr,
            Class,
            If,
            For
        };
    }

    CHICANE_GRID String toString(Grid::WatchSlot inValue);
}
