#pragma once

#include "Chicane/Core/Math/Bounds/2D.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/ScrollBar.hpp"
#include "Chicane/Grid/Component/ScrollBar/Flags.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ScrollBarProperties
        {
        public:
            inline void destroy()
            {
                delete trackBar;
                delete thumbBar;

                trackBar = nullptr;
                thumbBar = nullptr;
            }

            inline void append(std::vector<Component*>& outComponents) const
            {
                if (trackBar)
                {
                    outComponents.push_back(trackBar);
                }

                if (thumbBar)
                {
                    outComponents.push_back(thumbBar);
                }
            }

        public:
            // Flags
            ScrollBarFlags flags = ScrollBarFlags::None;

            // Drag
            float          grab = 0.0f;

            // Bounds
            Bounds2D       track = {};
            Bounds2D       thumb = {};

            // Parts
            ScrollBar*     trackBar = nullptr;
            ScrollBar*     thumbBar = nullptr;
        };
    }
}
