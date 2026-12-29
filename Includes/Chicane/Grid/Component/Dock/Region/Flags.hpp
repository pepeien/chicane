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
        enum class DockRegionFlags : std::uint8_t
        {
            None      = 0,
            CanResize = 1 << 0
        };

        inline constexpr DockRegionFlags operator|(DockRegionFlags inLeft, DockRegionFlags inRight)
        {
            return static_cast<DockRegionFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr DockRegionFlags operator&(DockRegionFlags inLeft, DockRegionFlags inRight)
        {
            return static_cast<DockRegionFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline DockRegionFlags& operator|=(DockRegionFlags& inLeft, DockRegionFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline DockRegionFlags& operator&=(DockRegionFlags& inLeft, DockRegionFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr DockRegionFlags operator~(DockRegionFlags inValue)
        {
            return static_cast<DockRegionFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DockRegionFlags inFlags, DockRegionFlags inFlag)
        {
            return (inFlags & inFlag) != DockRegionFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::DockRegionFlags inValue);
}
