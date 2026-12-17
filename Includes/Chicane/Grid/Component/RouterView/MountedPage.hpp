#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        struct CHICANE_GRID RouterViewMountedPage
        {
            String     path = {};
            Component* page = nullptr;
        };
    }
}
