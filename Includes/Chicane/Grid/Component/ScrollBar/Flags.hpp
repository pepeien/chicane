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
        enum class ScrollBarFlags : std::uint8_t
        {
            None     = 0,
            Visible  = 1 << 0,
            Dragging = 1 << 1
        };

        inline constexpr ScrollBarFlags operator|(ScrollBarFlags inLeft, ScrollBarFlags inRight)
        {
            return static_cast<ScrollBarFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr ScrollBarFlags operator&(ScrollBarFlags inLeft, ScrollBarFlags inRight)
        {
            return static_cast<ScrollBarFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline ScrollBarFlags& operator|=(ScrollBarFlags& inLeft, ScrollBarFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline ScrollBarFlags& operator&=(ScrollBarFlags& inLeft, ScrollBarFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr ScrollBarFlags operator~(ScrollBarFlags inValue)
        {
            return static_cast<ScrollBarFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(ScrollBarFlags inFlags, ScrollBarFlags inFlag)
        {
            return (inFlags & inFlag) != ScrollBarFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::ScrollBarFlags inValue);
}
