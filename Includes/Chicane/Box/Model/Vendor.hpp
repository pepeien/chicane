#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class ModelVendor : std::uint8_t
        {
            Undefined, // N/A
            Wavefront, // .obj
            Gltf,      // .gltf / .glb
            Cooked     // Unique geometry written by import
        };
    }

    CHICANE_BOX String toString(Box::ModelVendor inValue);
}
