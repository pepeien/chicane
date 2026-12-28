#pragma once

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Motion
        {
        public:
            String      clip;
            float       elapsed       = 0.0f;

            float       transElapsed  = 0.0f;
            float       fromOpacity   = 1.0f;
            float       toOpacity     = 1.0f;
            Color::Rgba fromBg        = Color::Rgba(0, 0, 0, 0);
            Color::Rgba toBg          = Color::Rgba(0, 0, 0, 0);
            Color::Rgba fromColor     = Color::Rgba(255, 255, 255, 255);
            Color::Rgba toColor       = Color::Rgba(255, 255, 255, 255);

            bool        bTransOpacity = false;
            bool        bTransBg      = false;
            bool        bTransColor   = false;
        };
    }
}
