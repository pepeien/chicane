#pragma once

#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Glyph.hpp"
#include "Chicane/Grid/Size.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID GlyphRun
        {
        public:
            float              width    = 0.0f;
            float              height   = 0.0f;
            float              fontSize = Size::ROOT_FONT_SIZE;

            String             font;
            String             text;
            std::vector<Glyph> glyphs;
        };
    }
}
