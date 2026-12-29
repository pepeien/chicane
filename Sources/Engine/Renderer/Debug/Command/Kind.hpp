#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Renderer
    {
        namespace Debug
        {
            CH_ENUM()
            enum class TraceCommandKind : std::uint8_t
            {
                Push,
                Prune
            };
        }
    }
}
