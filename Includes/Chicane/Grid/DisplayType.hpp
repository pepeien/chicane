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
        enum class Display : std::uint8_t
        {
            Block = 0,
            Flex,
            None,
            Contents
        };
    }

    CHICANE_GRID String toString(Grid::Display inValue);
}
