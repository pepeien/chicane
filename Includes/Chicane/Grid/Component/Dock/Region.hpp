#pragma once

#include "Chicane/Core/Math/Bounds/2D.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Dock/Region/Flags.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID DockRegion
        {
        public:
            // Flags
            DockRegionFlags flags = DockRegionFlags::None;

            // Bounds
            Bounds2D        box = {};
            Bounds2D        gap = {};
        };
    }
}
