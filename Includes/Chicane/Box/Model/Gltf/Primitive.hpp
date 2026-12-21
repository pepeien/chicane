#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Model/Gltf/Primitive/Flags.hpp"

#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        namespace ModelGltf
        {
            struct CHICANE_BOX Primitive
            {
            public:
                // Flags
                PrimitiveFlags     flags = PrimitiveFlags::None;

                // Identity
                String             name     = String::sEmpty();
                std::int32_t       material = -1;

                // Position
                std::vector<float> positions          = {};
                std::int32_t       positionComponents = 0;

                // Normal
                std::vector<float> normals          = {};
                std::int32_t       normalComponents = 0;

                // UV
                std::vector<float> uvs          = {};
                std::int32_t       uvComponents = 0;

                // Tangent
                std::vector<float> tangents          = {};
                std::int32_t       tangentComponents = 0;

                // Index
                Vertex::Indices    indices = {};
            };
        }
    }
}
