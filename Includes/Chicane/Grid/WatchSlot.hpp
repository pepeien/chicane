#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class WatchSlot : std::uint8_t
        {
            Text = 0,
            Attr,
            Class,
            If,
            For
        };
    }
}
