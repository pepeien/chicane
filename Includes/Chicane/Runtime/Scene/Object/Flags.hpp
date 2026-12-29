#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class ObjectFlags : std::uint8_t
    {
        None       = 0,
        HasLoaded  = 1 << 0,
        CanTick    = 1 << 1,
        CanCollide = 1 << 2
    };

    inline constexpr ObjectFlags operator|(ObjectFlags inLeft, ObjectFlags inRight)
    {
        return static_cast<ObjectFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr ObjectFlags operator&(ObjectFlags inLeft, ObjectFlags inRight)
    {
        return static_cast<ObjectFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline ObjectFlags& operator|=(ObjectFlags& inLeft, ObjectFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline ObjectFlags& operator&=(ObjectFlags& inLeft, ObjectFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr ObjectFlags operator~(ObjectFlags inValue)
    {
        return static_cast<ObjectFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(ObjectFlags inFlags, ObjectFlags inFlag)
    {
        return (inFlags & inFlag) != ObjectFlags::None;
    }

    CHICANE_RUNTIME String toString(ObjectFlags inValue);
}
