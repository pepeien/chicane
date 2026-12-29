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
        enum class DockPanelFlags : std::uint8_t
        {
            None      = 0,
            Resizable = 1 << 0,
            Grabbable = 1 << 1
        };

        inline constexpr DockPanelFlags operator|(DockPanelFlags inLeft, DockPanelFlags inRight)
        {
            return static_cast<DockPanelFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr DockPanelFlags operator&(DockPanelFlags inLeft, DockPanelFlags inRight)
        {
            return static_cast<DockPanelFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline DockPanelFlags& operator|=(DockPanelFlags& inLeft, DockPanelFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline DockPanelFlags& operator&=(DockPanelFlags& inLeft, DockPanelFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr DockPanelFlags operator~(DockPanelFlags inValue)
        {
            return static_cast<DockPanelFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DockPanelFlags inFlags, DockPanelFlags inFlag)
        {
            return (inFlags & inFlag) != DockPanelFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::DockPanelFlags inValue);
}
