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
        enum class StyleAlignment : std::uint8_t
        {
            Start,
            Center,
            End
        };

        StyleAlignment toAlignment(const String& inText);
    }

    CHICANE_GRID String toString(Grid::StyleAlignment inValue);
}
