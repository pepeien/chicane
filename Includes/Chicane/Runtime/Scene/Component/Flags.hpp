#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class SceneComponentFlags : std::uint8_t
    {
        None   = 0,
        Active = 1 << 0
    };

    inline constexpr SceneComponentFlags operator|(SceneComponentFlags inLeft, SceneComponentFlags inRight)
    {
        return static_cast<SceneComponentFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr SceneComponentFlags operator&(SceneComponentFlags inLeft, SceneComponentFlags inRight)
    {
        return static_cast<SceneComponentFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline SceneComponentFlags& operator|=(SceneComponentFlags& inLeft, SceneComponentFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline SceneComponentFlags& operator&=(SceneComponentFlags& inLeft, SceneComponentFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr SceneComponentFlags operator~(SceneComponentFlags inValue)
    {
        return static_cast<SceneComponentFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(SceneComponentFlags inFlags, SceneComponentFlags inFlag)
    {
        return (inFlags & inFlag) != SceneComponentFlags::None;
    }

    CHICANE_RUNTIME String toString(SceneComponentFlags inValue);
}
