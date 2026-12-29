#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class ActorFlags : std::uint8_t
    {
        None       = 0,
        CanCollide = 1 << 0
    };

    inline constexpr ActorFlags operator|(ActorFlags inLeft, ActorFlags inRight)
    {
        return static_cast<ActorFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr ActorFlags operator&(ActorFlags inLeft, ActorFlags inRight)
    {
        return static_cast<ActorFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline ActorFlags& operator|=(ActorFlags& inLeft, ActorFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline ActorFlags& operator&=(ActorFlags& inLeft, ActorFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr ActorFlags operator~(ActorFlags inValue)
    {
        return static_cast<ActorFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(ActorFlags inFlags, ActorFlags inFlag)
    {
        return (inFlags & inFlag) != ActorFlags::None;
    }

    CHICANE_RUNTIME String toString(ActorFlags inValue);
}
