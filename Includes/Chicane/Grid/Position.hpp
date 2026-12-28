#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class Position : std::uint8_t
        {
            Relative = 0,
            Absolute
        };
    }
}
