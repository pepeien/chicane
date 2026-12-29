#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class SceneFlags : std::uint8_t
    {
        None   = 0,
        Loaded = 1 << 0
    };

    inline constexpr SceneFlags operator|(SceneFlags inLeft, SceneFlags inRight)
    {
        return static_cast<SceneFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr SceneFlags operator&(SceneFlags inLeft, SceneFlags inRight)
    {
        return static_cast<SceneFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline SceneFlags& operator|=(SceneFlags& inLeft, SceneFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline SceneFlags& operator&=(SceneFlags& inLeft, SceneFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr SceneFlags operator~(SceneFlags inValue)
    {
        return static_cast<SceneFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(SceneFlags inFlags, SceneFlags inFlag)
    {
        return (inFlags & inFlag) != SceneFlags::None;
    }

    CHICANE_RUNTIME String toString(SceneFlags inValue);
}
