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
            enum class BlendMode : std::uint8_t
            {
                None,
                Alpha,
                Additive
            };
        }
    }

    CHICANE_RENDERER String toString(Renderer::RHI::BlendMode inValue);
}
