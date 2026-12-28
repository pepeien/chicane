#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        enum class DrawKind : std::uint8_t
        {
            Quad = 0,
            GlyphRun,
            Mesh
        };
    }
}
