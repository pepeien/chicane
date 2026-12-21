#pragma once

#include <cstdint>

#include "Chicane/Core/Math/Vec.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Resource.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER Settings
        {
        public:
            // Resolution
            Vec<2, std::uint32_t> resolution = Vec<2, std::uint32_t>(0U);

            // Frame
            std::uint32_t         framesInFlight = 3;

            // Resource
            ResourceBudget        resourceBudget = {
                {Resource::Scene,          0.4f         }, // VRAM 40%
                {Resource::SceneIndices,   0.4f * 0.2f  }, // Scene 20%
                {Resource::SceneVertices,  0.4f * 0.6f  }, // Scene 60%
                {Resource::SceneInstances, 0.4f * 0.15f }, // Scene 20%

                {Resource::Texture,        0.4f         }, // VRAM 40%

                {Resource::UI,             0.15f        }, // VRAM 15%
                {Resource::UIIndices,      0.15f * 0.15f}, // UI 15%
                {Resource::UIVertices,     0.15f * 0.5f }, // UI 50%
                {Resource::UIInstances,    0.15f * 0.15f}, // UI 15%
                {Resource::UIGlyphs,       0.15f * 0.2f }, // UI 20%
            };
        };
    }
}