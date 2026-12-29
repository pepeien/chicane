#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class PhysicsFlags : std::uint8_t
    {
        None         = 0,
        SyncingBody  = 1 << 0,
        PullingActor = 1 << 1
    };

    inline constexpr PhysicsFlags operator|(PhysicsFlags inLeft, PhysicsFlags inRight)
    {
        return static_cast<PhysicsFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr PhysicsFlags operator&(PhysicsFlags inLeft, PhysicsFlags inRight)
    {
        return static_cast<PhysicsFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline PhysicsFlags& operator|=(PhysicsFlags& inLeft, PhysicsFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline PhysicsFlags& operator&=(PhysicsFlags& inLeft, PhysicsFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr PhysicsFlags operator~(PhysicsFlags inValue)
    {
        return static_cast<PhysicsFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(PhysicsFlags inFlags, PhysicsFlags inFlag)
    {
        return (inFlags & inFlag) != PhysicsFlags::None;
    }

    CHICANE_RUNTIME String toString(PhysicsFlags inValue);
}
