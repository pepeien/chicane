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
        enum class ScrollableFlags : std::uint8_t
        {
            None                 = 0,
            HasVirtualContent    = 1 << 0,
            ReserveHorizontalBar = 1 << 1,
            ReserveVerticalBar   = 1 << 2
        };

        inline constexpr ScrollableFlags operator|(ScrollableFlags inLeft, ScrollableFlags inRight)
        {
            return static_cast<ScrollableFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr ScrollableFlags operator&(ScrollableFlags inLeft, ScrollableFlags inRight)
        {
            return static_cast<ScrollableFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline ScrollableFlags& operator|=(ScrollableFlags& inLeft, ScrollableFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline ScrollableFlags& operator&=(ScrollableFlags& inLeft, ScrollableFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr ScrollableFlags operator~(ScrollableFlags inValue)
        {
            return static_cast<ScrollableFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(ScrollableFlags inFlags, ScrollableFlags inFlag)
        {
            return (inFlags & inFlag) != ScrollableFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::ScrollableFlags inValue);
}
