#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class SceneScriptFlags : std::uint8_t
    {
        None    = 0,
        Closing = 1 << 0
    };

    inline constexpr SceneScriptFlags operator|(SceneScriptFlags inLeft, SceneScriptFlags inRight)
    {
        return static_cast<SceneScriptFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr SceneScriptFlags operator&(SceneScriptFlags inLeft, SceneScriptFlags inRight)
    {
        return static_cast<SceneScriptFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline SceneScriptFlags& operator|=(SceneScriptFlags& inLeft, SceneScriptFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline SceneScriptFlags& operator&=(SceneScriptFlags& inLeft, SceneScriptFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr SceneScriptFlags operator~(SceneScriptFlags inValue)
    {
        return static_cast<SceneScriptFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(SceneScriptFlags inFlags, SceneScriptFlags inFlag)
    {
        return (inFlags & inFlag) != SceneScriptFlags::None;
    }

    CHICANE_RUNTIME String toString(SceneScriptFlags inValue);
}
