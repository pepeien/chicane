#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Grid.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_ENUM(Flags)
        enum class AnimatableFlags : std::uint8_t
        {
            None               = 0,
            AnimationReady     = 1 << 0,
            ReplayingAnimation = 1 << 1
        };

        inline constexpr AnimatableFlags operator|(AnimatableFlags inLeft, AnimatableFlags inRight)
        {
            return static_cast<AnimatableFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr AnimatableFlags operator&(AnimatableFlags inLeft, AnimatableFlags inRight)
        {
            return static_cast<AnimatableFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline AnimatableFlags& operator|=(AnimatableFlags& inLeft, AnimatableFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline AnimatableFlags& operator&=(AnimatableFlags& inLeft, AnimatableFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr AnimatableFlags operator~(AnimatableFlags inValue)
        {
            return static_cast<AnimatableFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(AnimatableFlags inFlags, AnimatableFlags inFlag)
        {
            return (inFlags & inFlag) != AnimatableFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::AnimatableFlags inValue);
}
