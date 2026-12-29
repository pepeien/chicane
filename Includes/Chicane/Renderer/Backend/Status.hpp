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
        enum class BackendStatus : std::uint8_t
        {
            Running,
            Shutdown
        };
    }

    CHICANE_RENDERER String toString(Renderer::BackendStatus inValue);
}
