#pragma once

#include <vector>

#include "Chicane/Drift.hpp"

namespace Chicane
{
    namespace Drift
    {
        struct CHICANE_DRIFT TweenRange
        {
        public:
            // Range
            std::vector<float> from;
            std::vector<float> to;
        };
    }
}
