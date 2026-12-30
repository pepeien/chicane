#pragma once

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Size.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID GlyphDraw
        {
        public:
            Vec2        origin;

            Color::Rgba color;
            float       fontSize = Size::ROOT_FONT_SIZE;

            String      text;
        };

        inline bool operator==(const GlyphDraw& inLeft, const GlyphDraw& inRight)
        {
            return inLeft.origin == inRight.origin && inLeft.color == inRight.color &&
                   inLeft.fontSize == inRight.fontSize && inLeft.text == inRight.text;
        }
    }
}
