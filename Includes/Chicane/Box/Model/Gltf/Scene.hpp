#pragma once

#include <vector>

#include "Chicane/Box/Model/Gltf/Instance.hpp"
#include "Chicane/Box/Model/Parsed.hpp"
#include "Chicane/Box/Model/Parsed/Map.hpp"

namespace Chicane
{
    namespace Box
    {
        namespace ModelGltf
        {
            struct CHICANE_BOX Scene
            {
            public:
                // Geometry
                ModelParsedMap        geometry = {};

                // Instance
                std::vector<Instance> instances = {};
            };
        }
    }
}
