#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        using NodeId = std::uint32_t;

        constexpr NodeId InvalidNode = 0;
    }
}
