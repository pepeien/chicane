#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Renderer.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Renderer
    {
        CH_ENUM(Flags)
        enum class DrawTextureFlags : std::uint8_t
        {
            None             = 0,
            OpaqueAlpha      = 1 << 0,
            TranslucentAlpha = 1 << 1,
            OpaqueMask       = 1 << 2,
            TranslucentMask  = 1 << 3
        };

        inline constexpr DrawTextureFlags operator|(DrawTextureFlags inLeft, DrawTextureFlags inRight)
        {
            return static_cast<DrawTextureFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr DrawTextureFlags operator&(DrawTextureFlags inLeft, DrawTextureFlags inRight)
        {
            return static_cast<DrawTextureFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline DrawTextureFlags& operator|=(DrawTextureFlags& inLeft, DrawTextureFlags inRight)
        {
            inLeft = inLeft | inRight;
            return inLeft;
        }

        inline DrawTextureFlags& operator&=(DrawTextureFlags& inLeft, DrawTextureFlags inRight)
        {
            inLeft = inLeft & inRight;
            return inLeft;
        }

        inline constexpr DrawTextureFlags operator~(DrawTextureFlags inValue)
        {
            return static_cast<DrawTextureFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DrawTextureFlags inFlags, DrawTextureFlags inFlag)
        {
            return (inFlags & inFlag) != DrawTextureFlags::None;
        }
    }

    CHICANE_RENDERER String toString(Renderer::DrawTextureFlags inValue);
}
