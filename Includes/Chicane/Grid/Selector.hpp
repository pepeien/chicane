#pragma once

#include <vector>

#include "Chicane/Grid/Selector/Simple.hpp"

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
