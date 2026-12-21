#pragma once

#include "Chicane/Drift.hpp"

namespace Chicane
{
    namespace Drift
    {
        struct CHICANE_DRIFT TweenTiming
        {
        public:
            // Sample
            float elapsed = 0.0f;

            // Settings
            float duration = 0.0f;
            float delay    = 0.0f;
            float speed    = 1.0f;
        };
    }
}
