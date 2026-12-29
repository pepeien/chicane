#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Drift.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Drift
    {
        CH_ENUM(Flags)
        enum class PlayerFill : std::uint8_t
        {
            None      = 0,
            Backwards = 1 << 0,
            Forwards  = 1 << 1
        };

        inline constexpr PlayerFill operator|(PlayerFill inLeft, PlayerFill inRight)
        {
            return static_cast<PlayerFill>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr PlayerFill operator&(PlayerFill inLeft, PlayerFill inRight)
        {
            return static_cast<PlayerFill>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline PlayerFill& operator|=(PlayerFill& inLeft, PlayerFill inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline PlayerFill& operator&=(PlayerFill& inLeft, PlayerFill inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr PlayerFill operator~(PlayerFill inValue)
        {
            return static_cast<PlayerFill>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(PlayerFill inFill, PlayerFill inFlag)
        {
            return (inFill & inFlag) != PlayerFill::None;
        }
    }

    CHICANE_DRIFT String toString(Drift::PlayerFill inValue);
}
