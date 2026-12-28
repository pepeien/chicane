#pragma once

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Quad
        {
        public:
            Vec2        min;
            Vec2        max;

            Color::Rgba color;
            float       backdropBlur = 0.0f;
        };

        inline bool operator==(const Quad& inLeft, const Quad& inRight)
        {
            return inLeft.min == inRight.min && inLeft.max == inRight.max && inLeft.color == inRight.color &&
                   inLeft.backdropBlur == inRight.backdropBlur;
        }
    }
}
