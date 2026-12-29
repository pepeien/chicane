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
        enum class PlayerFlags : std::uint8_t
        {
            None     = 0,
            Finished = 1 << 0
        };

        inline constexpr PlayerFlags operator|(PlayerFlags inLeft, PlayerFlags inRight)
        {
            return static_cast<PlayerFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr PlayerFlags operator&(PlayerFlags inLeft, PlayerFlags inRight)
        {
            return static_cast<PlayerFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline PlayerFlags& operator|=(PlayerFlags& inLeft, PlayerFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline PlayerFlags& operator&=(PlayerFlags& inLeft, PlayerFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr PlayerFlags operator~(PlayerFlags inValue)
        {
            return static_cast<PlayerFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(PlayerFlags inFlags, PlayerFlags inFlag)
        {
            return (inFlags & inFlag) != PlayerFlags::None;
        }
    }

    CHICANE_DRIFT String toString(Drift::PlayerFlags inValue);
}
