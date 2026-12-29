#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class SoundComponentFlags : std::uint8_t
    {
        None   = 0,
        Loaded = 1 << 0
    };

    inline constexpr SoundComponentFlags operator|(SoundComponentFlags inLeft, SoundComponentFlags inRight)
    {
        return static_cast<SoundComponentFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr SoundComponentFlags operator&(SoundComponentFlags inLeft, SoundComponentFlags inRight)
    {
        return static_cast<SoundComponentFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline SoundComponentFlags& operator|=(SoundComponentFlags& inLeft, SoundComponentFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline SoundComponentFlags& operator&=(SoundComponentFlags& inLeft, SoundComponentFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr SoundComponentFlags operator~(SoundComponentFlags inValue)
    {
        return static_cast<SoundComponentFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(SoundComponentFlags inFlags, SoundComponentFlags inFlag)
    {
        return (inFlags & inFlag) != SoundComponentFlags::None;
    }

    CHICANE_RUNTIME String toString(SoundComponentFlags inValue);
}
