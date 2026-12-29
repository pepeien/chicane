#pragma once

#include <cstdint>

#include "Chicane/Box.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM(Flags)
        enum class TextureFlags : std::uint8_t
        {
            None   = 0,
            Normal = 1 << 0
        };

        inline constexpr TextureFlags operator|(TextureFlags inLeft, TextureFlags inRight)
        {
            return static_cast<TextureFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr TextureFlags operator&(TextureFlags inLeft, TextureFlags inRight)
        {
            return static_cast<TextureFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline TextureFlags& operator|=(TextureFlags& inLeft, TextureFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline TextureFlags& operator&=(TextureFlags& inLeft, TextureFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr TextureFlags operator~(TextureFlags inValue)
        {
            return static_cast<TextureFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(TextureFlags inFlags, TextureFlags inFlag)
        {
            return (inFlags & inFlag) != TextureFlags::None;
        }
    }

    CHICANE_BOX String toString(Box::TextureFlags inValue);
}
