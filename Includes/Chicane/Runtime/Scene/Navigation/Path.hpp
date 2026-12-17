#pragma once

#include <vector>

#include "Chicane/Core/Math/Vec/Vec3.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    namespace Navigation
    {
        struct CHICANE_RUNTIME Path
        {
        public:
            bool              bWasFound = false;
            std::vector<Vec3> points    = {};
        };
    }
}
