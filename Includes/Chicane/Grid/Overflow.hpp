#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class Overflow : std::uint8_t
        {
            Visible = 0,
            Hidden
        };
    }
}
