#pragma once

#include <cstddef>

#include "Chicane/Renderer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER BackendTelemetry
        {
        public:
            std::size_t vram     = 0;
            float       gpuDelta = 0.0f;
        };
    }
}
