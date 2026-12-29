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
        enum class StyleAnimatorFlags : std::uint8_t
        {
            None      = 0,
            HasPlayer = 1 << 0
        };

        inline constexpr StyleAnimatorFlags operator|(StyleAnimatorFlags inLeft, StyleAnimatorFlags inRight)
        {
            return static_cast<StyleAnimatorFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr StyleAnimatorFlags operator&(StyleAnimatorFlags inLeft, StyleAnimatorFlags inRight)
        {
            return static_cast<StyleAnimatorFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline StyleAnimatorFlags& operator|=(StyleAnimatorFlags& inLeft, StyleAnimatorFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline StyleAnimatorFlags& operator&=(StyleAnimatorFlags& inLeft, StyleAnimatorFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr StyleAnimatorFlags operator~(StyleAnimatorFlags inValue)
        {
            return static_cast<StyleAnimatorFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(StyleAnimatorFlags inFlags, StyleAnimatorFlags inFlag)
        {
            return (inFlags & inFlag) != StyleAnimatorFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::StyleAnimatorFlags inValue);
}
