#pragma once

#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Route.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ViewRouting
        {
        public:
            String             path  = "";
            String             route = String::sEmpty();
            std::vector<Route> routes;
        };
    }
}
