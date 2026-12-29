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
        enum class TweenFlags : std::uint8_t
        {
            None     = 0,
            Finished = 1 << 0
        };

        inline constexpr TweenFlags operator|(TweenFlags inLeft, TweenFlags inRight)
        {
            return static_cast<TweenFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr TweenFlags operator&(TweenFlags inLeft, TweenFlags inRight)
        {
            return static_cast<TweenFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline TweenFlags& operator|=(TweenFlags& inLeft, TweenFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline TweenFlags& operator&=(TweenFlags& inLeft, TweenFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr TweenFlags operator~(TweenFlags inValue)
        {
            return static_cast<TweenFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(TweenFlags inFlags, TweenFlags inFlag)
        {
            return (inFlags & inFlag) != TweenFlags::None;
        }
    }

    CHICANE_DRIFT String toString(Drift::TweenFlags inValue);
}
