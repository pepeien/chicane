#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Drift/Easing/Curve.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/Animation/Flags.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID StyleAnimation
        {
        public:
            StyleAnimation();

        public:
            // Flags
            StyleAnimationFlags flags;

            // Properties
            String              name;
            float               duration;
            float               delay;
            int                 iterations;

            // Easing
            Drift::EasingCurve  easing;
        };
    }
}
