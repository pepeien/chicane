#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID WindowMove
        {
        public:
            Vec2 delta  = Vec2::sZero();
            Vec2 cursor = Vec2::sZero();
        };
    }
}
