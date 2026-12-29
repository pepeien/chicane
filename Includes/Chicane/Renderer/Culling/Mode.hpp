#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Renderer.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Renderer
    {
        CH_ENUM()
        enum class CullingMode : std::uint8_t
        {
            None,
            Front,
            Back,
            FrontAndBack
        };
    }

    CHICANE_RENDERER String toString(Renderer::CullingMode inValue);
}
