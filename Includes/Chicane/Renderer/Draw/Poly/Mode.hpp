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
        enum class DrawPolyMode : std::uint8_t
        {
            Fill,
            Line
        };
    }

    CHICANE_RENDERER String toString(Renderer::DrawPolyMode inValue);
}
