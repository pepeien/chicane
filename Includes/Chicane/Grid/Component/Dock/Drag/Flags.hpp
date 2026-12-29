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
        enum class DockDragFlags : std::uint8_t
        {
            None   = 0,
            Active = 1 << 0
        };

        inline constexpr DockDragFlags operator|(DockDragFlags inLeft, DockDragFlags inRight)
        {
            return static_cast<DockDragFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr DockDragFlags operator&(DockDragFlags inLeft, DockDragFlags inRight)
        {
            return static_cast<DockDragFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline DockDragFlags& operator|=(DockDragFlags& inLeft, DockDragFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline DockDragFlags& operator&=(DockDragFlags& inLeft, DockDragFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr DockDragFlags operator~(DockDragFlags inValue)
        {
            return static_cast<DockDragFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DockDragFlags inFlags, DockDragFlags inFlag)
        {
            return (inFlags & inFlag) != DockDragFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::DockDragFlags inValue);
}
