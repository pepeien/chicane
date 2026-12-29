#pragma once

#include <cstdint>

#include "Chicane/Box.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM(Flags)
        enum class FontGlyphCurveCollectorFlags : std::uint8_t
        {
            None = 0,
            Open = 1 << 0
        };

        inline constexpr FontGlyphCurveCollectorFlags operator|(
            FontGlyphCurveCollectorFlags inLeft, FontGlyphCurveCollectorFlags inRight
        )
        {
            return static_cast<FontGlyphCurveCollectorFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr FontGlyphCurveCollectorFlags operator&(
            FontGlyphCurveCollectorFlags inLeft, FontGlyphCurveCollectorFlags inRight
        )
        {
            return static_cast<FontGlyphCurveCollectorFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline FontGlyphCurveCollectorFlags& operator|=(
            FontGlyphCurveCollectorFlags& inLeft, FontGlyphCurveCollectorFlags inRight
        )
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline FontGlyphCurveCollectorFlags& operator&=(
            FontGlyphCurveCollectorFlags& inLeft, FontGlyphCurveCollectorFlags inRight
        )
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr FontGlyphCurveCollectorFlags operator~(FontGlyphCurveCollectorFlags inValue)
        {
            return static_cast<FontGlyphCurveCollectorFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(FontGlyphCurveCollectorFlags inFlags, FontGlyphCurveCollectorFlags inFlag)
        {
            return (inFlags & inFlag) != FontGlyphCurveCollectorFlags::None;
        }
    }

    CHICANE_BOX String toString(Box::FontGlyphCurveCollectorFlags inValue);
}
