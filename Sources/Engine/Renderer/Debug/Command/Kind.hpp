#pragma once

#include <cstdint>

namespace Chicane
{
    namespace Renderer
    {
        namespace Debug
        {
            enum class TraceCommandKind : std::uint8_t
            {
                Push,
                Prune
            };
        }
    }
}
