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
        enum class ViewFlags : std::uint8_t
        {
            None         = 0,
            AdvanceTicks = 1 << 0
        };

        inline constexpr ViewFlags operator|(ViewFlags inLeft, ViewFlags inRight)
        {
            return static_cast<ViewFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr ViewFlags operator&(ViewFlags inLeft, ViewFlags inRight)
        {
            return static_cast<ViewFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline ViewFlags& operator|=(ViewFlags& inLeft, ViewFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline ViewFlags& operator&=(ViewFlags& inLeft, ViewFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr ViewFlags operator~(ViewFlags inValue)
        {
            return static_cast<ViewFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(ViewFlags inFlags, ViewFlags inFlag)
        {
            return (inFlags & inFlag) != ViewFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::ViewFlags inValue);
}
