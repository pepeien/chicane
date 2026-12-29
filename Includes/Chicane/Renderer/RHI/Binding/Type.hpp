#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Renderer.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Renderer
    {
        namespace RHI
        {
            CH_ENUM()
            enum class BindingType : std::uint8_t
            {
                UniformBuffer,
                StorageBuffer,
                SampledImage
            };
        }
    }

    CHICANE_RENDERER String toString(Renderer::RHI::BindingType inValue);
}
