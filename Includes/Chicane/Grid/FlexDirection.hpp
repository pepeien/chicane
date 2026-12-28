#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class FlexDirection : std::uint8_t
        {
            Column = 0,
            Row
        };
    }
}
