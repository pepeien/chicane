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
            enum class BufferUsage : std::uint8_t
            {
                Vertex,
                Index,
                Uniform,
                Storage
            };
        }
    }

    CHICANE_RENDERER String toString(Renderer::RHI::BufferUsage inValue);
}
