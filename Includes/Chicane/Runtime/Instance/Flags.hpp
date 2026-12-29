#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    CH_ENUM(Flags)
    enum class InstanceFlags : std::uint8_t
    {
        None    = 0,
        Started = 1 << 0
    };

    inline constexpr InstanceFlags operator|(InstanceFlags inLeft, InstanceFlags inRight)
    {
        return static_cast<InstanceFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr InstanceFlags operator&(InstanceFlags inLeft, InstanceFlags inRight)
    {
        return static_cast<InstanceFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline InstanceFlags& operator|=(InstanceFlags& inLeft, InstanceFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline InstanceFlags& operator&=(InstanceFlags& inLeft, InstanceFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr InstanceFlags operator~(InstanceFlags inValue)
    {
        return static_cast<InstanceFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(InstanceFlags inFlags, InstanceFlags inFlag)
    {
        return (inFlags & inFlag) != InstanceFlags::None;
    }

    CHICANE_RUNTIME String toString(InstanceFlags inValue);
}
