#pragma once

#include "Chicane/Grid/Length.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Edges
        {
        public:
            Length top    { "0px" };
            Length right  { "0px" };
            Length bottom { "0px" };
            Length left   { "0px" };
        };

        inline bool operator==(const Edges& inLeft, const Edges& inRight)
        {
            return inLeft.top == inRight.top && inLeft.right == inRight.right &&
                   inLeft.bottom == inRight.bottom && inLeft.left == inRight.left;
        }
    }
}
