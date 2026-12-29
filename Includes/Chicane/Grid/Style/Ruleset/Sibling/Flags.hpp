#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Grid.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM(Flags)
        enum class StyleSiblingFlags : std::uint8_t
        {
            None    = 0,
            OfType  = 1 << 0,
            FromEnd = 1 << 1
        };

        inline constexpr StyleSiblingFlags operator|(StyleSiblingFlags inLeft, StyleSiblingFlags inRight)
        {
            return static_cast<StyleSiblingFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr StyleSiblingFlags operator&(StyleSiblingFlags inLeft, StyleSiblingFlags inRight)
        {
            return static_cast<StyleSiblingFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline StyleSiblingFlags& operator|=(StyleSiblingFlags& inLeft, StyleSiblingFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline StyleSiblingFlags& operator&=(StyleSiblingFlags& inLeft, StyleSiblingFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr StyleSiblingFlags operator~(StyleSiblingFlags inValue)
        {
            return static_cast<StyleSiblingFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(StyleSiblingFlags inFlags, StyleSiblingFlags inFlag)
        {
            return (inFlags & inFlag) != StyleSiblingFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::StyleSiblingFlags inValue);
}
