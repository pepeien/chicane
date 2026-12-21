#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Frame.hpp"
#include "Chicane/Renderer/Instance/ViewTarget.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER InstanceFrames
        {
        public:
            std::vector<Frame>              frames;
            std::uint32_t                   current = 0;
            std::vector<InstanceViewTarget> viewTargets;
        };
    }
}
