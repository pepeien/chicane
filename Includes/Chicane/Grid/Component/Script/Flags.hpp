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
        enum class ComponentScriptFlags : std::uint8_t
        {
            None    = 0,
            Closing = 1 << 0
        };

        inline constexpr ComponentScriptFlags operator|(ComponentScriptFlags inLeft, ComponentScriptFlags inRight)
        {
            return static_cast<ComponentScriptFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr ComponentScriptFlags operator&(ComponentScriptFlags inLeft, ComponentScriptFlags inRight)
        {
            return static_cast<ComponentScriptFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline ComponentScriptFlags& operator|=(ComponentScriptFlags& inLeft, ComponentScriptFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline ComponentScriptFlags& operator&=(ComponentScriptFlags& inLeft, ComponentScriptFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr ComponentScriptFlags operator~(ComponentScriptFlags inValue)
        {
            return static_cast<ComponentScriptFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(ComponentScriptFlags inFlags, ComponentScriptFlags inFlag)
        {
            return (inFlags & inFlag) != ComponentScriptFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::ComponentScriptFlags inValue);
}
