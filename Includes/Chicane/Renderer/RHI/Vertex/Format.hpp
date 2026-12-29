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
            enum class VertexFormat : std::uint8_t
            {
                Float2,
                Float3,
                Float4
            };
        }
    }

    CHICANE_RENDERER String toString(Renderer::RHI::VertexFormat inValue);
}
