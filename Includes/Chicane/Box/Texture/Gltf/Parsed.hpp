#pragma once

#include <cstdint>
#include <map>
#include <unordered_map>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Texture/Gltf/Entry.hpp"

#include "Chicane/Core/Texture/Material.hpp"

namespace Chicane
{
    namespace Box
    {
        namespace TextureGltf
        {
            struct CHICANE_BOX Parsed
            {
            public:
                // Image
                std::vector<Entry>                                                        images = {};

                // Material
                std::unordered_map<std::int32_t, std::map<TextureMaterial, std::int32_t>> materials = {};

                // Emissive
                std::unordered_map<std::int32_t, float>                                   emissiveStrengths = {};
            };
        }
    }
}
