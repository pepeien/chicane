#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class CharacterFlags : std::uint8_t
    {
        None   = 0,
        Moving = 1 << 0
    };

    inline constexpr CharacterFlags operator|(CharacterFlags inLeft, CharacterFlags inRight)
    {
        return static_cast<CharacterFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr CharacterFlags operator&(CharacterFlags inLeft, CharacterFlags inRight)
    {
        return static_cast<CharacterFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline CharacterFlags& operator|=(CharacterFlags& inLeft, CharacterFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline CharacterFlags& operator&=(CharacterFlags& inLeft, CharacterFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr CharacterFlags operator~(CharacterFlags inValue)
    {
        return static_cast<CharacterFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(CharacterFlags inFlags, CharacterFlags inFlag)
    {
        return (inFlags & inFlag) != CharacterFlags::None;
    }

    CHICANE_RUNTIME String toString(CharacterFlags inValue);
}
