#pragma once

#include <vector>

#include "Chicane/Grid/SimpleSelector.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Selector
        {
        public:
            std::vector<SimpleSelector> parts;
        };
    }
}
