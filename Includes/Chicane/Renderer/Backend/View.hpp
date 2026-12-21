#pragma once

#include <array>
#include <cstdint>

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Backend/ViewTargetSlot.hpp"
#include "Chicane/Renderer/RHI/Image.hpp"
#include "Chicane/Renderer/RHI/Viewport.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER BackendView
        {
        public:
            RHI::Viewport                                      previewViewport = {};
            std::array<BackendViewTargetSlot, VIEW_TARGET_MAX> slots           = {};
            std::uint32_t                                      slotCount       = 0;
            RHI::Image                                         placeholder     = {};
        };
    }
}
