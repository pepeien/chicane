#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/Animated.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        struct CHICANE_GRID StyleSnapshot
        {
        public:
            const Component*      parent      = nullptr;
            StyleAnimatedValues   values      = {};
            StyleAnimatedMask     mask        = {};
            StyleTransitionLookup transitions = {};
        };
    }
}
