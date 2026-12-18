#pragma once

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Poly.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER DrawSkyInstance
        {
        public:
            bool     bIsVisible = true;
            DrawPoly model      = {};
            float    exposure   = 1.0f;
        };
    }
}