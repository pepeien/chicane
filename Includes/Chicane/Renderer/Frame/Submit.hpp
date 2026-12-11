#pragma once

#include <vector>

#include "Chicane/Renderer/Draw/Poly/2D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command.hpp"
#include "Chicane/Renderer/View/Target.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER FrameSubmit
        {
        public:
            const DrawPoly3DCommand*              scene     = nullptr;
            const std::vector<ViewTargetCommand>* views     = nullptr;
            const DrawPoly2DCommand*              ui        = nullptr;
            const DrawPoly2DCommand*              overlayUi = nullptr;
        };
    }
}
