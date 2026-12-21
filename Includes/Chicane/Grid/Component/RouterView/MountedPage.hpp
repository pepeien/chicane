#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"

namespace Chicane
{
    namespace Grid
    {

        struct CHICANE_GRID RouterViewMountedPage
        {
        public:
            // Route
            String     path = {};

            // Page
            Component* page = nullptr;
        };
    }
}
