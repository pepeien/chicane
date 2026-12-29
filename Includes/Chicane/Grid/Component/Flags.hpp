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
        enum class ComponentFlags : std::uint8_t
        {
            None                 = 0,
            DescendantPaintDirty = 1 << 0,
            CommandsDirty        = 1 << 1,
            HasOwnStyle          = 1 << 2,
            DeferFlowPosition    = 1 << 3,
            FlowDirty            = 1 << 4
        };

        inline constexpr ComponentFlags operator|(ComponentFlags inLeft, ComponentFlags inRight)
        {
            return static_cast<ComponentFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr ComponentFlags operator&(ComponentFlags inLeft, ComponentFlags inRight)
        {
            return static_cast<ComponentFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline ComponentFlags& operator|=(ComponentFlags& inLeft, ComponentFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline ComponentFlags& operator&=(ComponentFlags& inLeft, ComponentFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr ComponentFlags operator~(ComponentFlags inValue)
        {
            return static_cast<ComponentFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(ComponentFlags inFlags, ComponentFlags inFlag)
        {
            return (inFlags & inFlag) != ComponentFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::ComponentFlags inValue);
}
