#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class Display : std::uint8_t
        {
            Block = 0,
            Flex,
            None,
            Contents
        };
    }
}
