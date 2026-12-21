#pragma once

#include <cstdint>

#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID WindowResize
        {
        public:
            std::uint8_t edge   = 0;
            Vec2         cursor = Vec2::sZero();
            Vec2         extent = Vec2::sZero();
        };
    }
}
