#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM()
        enum class DrawKind : std::uint8_t
        {
            Quad = 0,
            GlyphRun,
            Mesh
        };
    }

    CHICANE_GRID String toString(Grid::DrawKind inValue);
}
