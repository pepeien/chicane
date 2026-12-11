#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"

namespace Chicane
{
    namespace Navigation
    {
        struct Obstacle
        {
        public:
            Vec2 min = Vec2::sZero();
            Vec2 max = Vec2::sZero();
        };
    }
}
