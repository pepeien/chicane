#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class ToolFlags : std::uint8_t
    {
        None  = 0,
        Guest = 1 << 0
    };

    inline constexpr ToolFlags operator|(ToolFlags inLeft, ToolFlags inRight)
    {
        return static_cast<ToolFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr ToolFlags operator&(ToolFlags inLeft, ToolFlags inRight)
    {
        return static_cast<ToolFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline ToolFlags& operator|=(ToolFlags& inLeft, ToolFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline ToolFlags& operator&=(ToolFlags& inLeft, ToolFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr ToolFlags operator~(ToolFlags inValue)
    {
        return static_cast<ToolFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(ToolFlags inFlags, ToolFlags inFlag)
    {
        return (inFlags & inFlag) != ToolFlags::None;
    }

    CHICANE_RUNTIME String toString(ToolFlags inValue);
}
