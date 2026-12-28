#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class Kind : std::uint8_t
        {
            Element = 0,
            Text,
            Pool
        };
    }
}
