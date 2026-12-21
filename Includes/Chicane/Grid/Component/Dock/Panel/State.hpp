#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Dock/Panel/Flags.hpp"
#include "Chicane/Grid/Component/Dock/Side.hpp"

namespace Chicane
{
    namespace Grid
    {
        class DockHandle;

        struct CHICANE_GRID DockPanelState
        {
        public:
            // Flags
            DockPanelFlags flags = DockPanelFlags::Resizable | DockPanelFlags::Grabbable;

            // Side
            DockSide       side = DockSide::Fill;

            // Size
            String         size    = String::sEmpty();
            String         minSize = String::sEmpty();
            String         maxSize = String::sEmpty();
            float          extent  = -1.0f;

            // Handle
            String         handleId = String::sEmpty();
            DockHandle*    handle   = nullptr;

            // Float
            Vec2           floatPosition = Vec2::sZero();
            Vec2           floatSize     = Vec2::sZero();
        };
    }
}
