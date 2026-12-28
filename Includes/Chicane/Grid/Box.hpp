#pragma once

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Box
        {
        public:
            float x = 0.0f;
            float y = 0.0f;

            float w = 0.0f;
            float h = 0.0f;
        };

        inline bool operator==(const Box& inLeft, const Box& inRight)
        {
            return inLeft.x == inRight.x && inLeft.y == inRight.y && inLeft.w == inRight.w &&
                   inLeft.h == inRight.h;
        }
    }
}
