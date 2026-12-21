#pragma once

#include "Chicane/Drift.hpp"

namespace Chicane
{
    namespace Drift
    {
        struct CHICANE_DRIFT PlayerTiming
        {
        public:
            // Sample
            float elapsed        = 0.0f;
            float remainingDelay = 0.0f;
            int   iteration      = 0;

            // Settings
            float delay = 0.0f;
            float speed = 1.0f;
        };
    }
}
