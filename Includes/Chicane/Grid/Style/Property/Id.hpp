#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM()
        enum class StylePropertyId : std::uint8_t
        {
            Opacity,
            Width,
            Height,
            MinWidth,
            MinHeight,
            MaxWidth,
            MaxHeight,
            ZIndex,
            ForegroundColor,
            BackgroundColor,
            FontSize,
            LetterSpacing,
            Filter,
            BackdropFilter,
            Transform,
            Translate,
            Rotate,
            Scale,
            TransformOrigin,
            MarginTop,
            MarginBottom,
            MarginLeft,
            MarginRight,
            PaddingTop,
            PaddingBottom,
            PaddingLeft,
            PaddingRight,
            BorderTopWidth,
            BorderRightWidth,
            BorderBottomWidth,
            BorderLeftWidth,
            BorderTopColor,
            BorderRightColor,
            BorderBottomColor,
            BorderLeftColor,
            GapTop,
            GapBottom,
            GapLeft,
            GapRight,
            Display,
            Count
        };
    }

    CHICANE_GRID String toString(Grid::StylePropertyId inValue);
}
