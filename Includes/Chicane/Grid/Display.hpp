#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/DrawItem.hpp"
#include "Chicane/Grid/Glyph/Draw.hpp"
#include "Chicane/Grid/Quad.hpp"

namespace Chicane
{
    namespace Grid
    {
        constexpr std::uint32_t NoSlot = 0xFFFFFFFFu;

        struct DisplayList
        {
        public:
            void clear()
            {
                items.clear();
                quads.clear();
                glyphs.clear();
            }

        public:
            std::vector<DrawItem>  items;

            std::vector<Quad>      quads;
            std::vector<GlyphDraw> glyphs;
        };
    }
}
