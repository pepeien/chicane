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
        enum class StyleAnimationFlags : std::uint8_t
        {
            None          = 0,
            Reverse       = 1 << 0,
            Alternate     = 1 << 1,
            Paused        = 1 << 2,
            FillForwards  = 1 << 3,
            FillBackwards = 1 << 4
        };

        inline constexpr StyleAnimationFlags operator|(StyleAnimationFlags inLeft, StyleAnimationFlags inRight)
        {
            return static_cast<StyleAnimationFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr StyleAnimationFlags operator&(StyleAnimationFlags inLeft, StyleAnimationFlags inRight)
        {
            return static_cast<StyleAnimationFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline StyleAnimationFlags& operator|=(StyleAnimationFlags& inLeft, StyleAnimationFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline StyleAnimationFlags& operator&=(StyleAnimationFlags& inLeft, StyleAnimationFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr StyleAnimationFlags operator~(StyleAnimationFlags inValue)
        {
            return static_cast<StyleAnimationFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(StyleAnimationFlags inFlags, StyleAnimationFlags inFlag)
        {
            return (inFlags & inFlag) != StyleAnimationFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::StyleAnimationFlags inValue);
}
