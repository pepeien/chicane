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
            enum class StoreOp : std::uint8_t
            {
                Store,
                DontCare
            };
        }
    }

    CHICANE_RENDERER String toString(Renderer::RHI::StoreOp inValue);
}
