#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ComponentLayout
        {
        public:
            Vec2  size           = Vec2::sZero();
            Vec2  scale          = Vec2::sZero();
            Vec2  offset         = Vec2::sZero();
            Vec2  cursor         = Vec2::sZero();
            float scratch        = 0.0f;
            Vec2  parentSize     = Vec2(-1.0f);
            float parentFontSize = -1.0f;
        };
    }
}
