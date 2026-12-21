#pragma once

#include <array>
#include <cstdint>

#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Texture/Material.hpp"

#include "Chicane/Renderer/Draw.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME MeshDrawGroup
    {
    public:
        // Asset
        Renderer::Draw::Reference                                     model    = {};
        std::array<Renderer::Draw::Reference, TEXTURE_MATERIAL_COUNT> textures = {};

        // Transform
        Mat4                                                          local     = Mat4::One;
        std::int32_t                                                  boneIndex = -1;

        // Material
        float                                                         emissiveStrength = 1.0f;
        float                                                         tileSize         = 0.0f;
    };
}
