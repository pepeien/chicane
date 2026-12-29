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
        enum class DrawResourceFlags : std::uint8_t
        {
            None     = 0,
            Dirty    = 1 << 0,
            Volatile = 1 << 1
        };

        inline constexpr DrawResourceFlags operator|(DrawResourceFlags inLeft, DrawResourceFlags inRight)
        {
            return static_cast<DrawResourceFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr DrawResourceFlags operator&(DrawResourceFlags inLeft, DrawResourceFlags inRight)
        {
            return static_cast<DrawResourceFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline DrawResourceFlags& operator|=(DrawResourceFlags& inLeft, DrawResourceFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline DrawResourceFlags& operator&=(DrawResourceFlags& inLeft, DrawResourceFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr DrawResourceFlags operator~(DrawResourceFlags inValue)
        {
            return static_cast<DrawResourceFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DrawResourceFlags inFlags, DrawResourceFlags inFlag)
        {
            return (inFlags & inFlag) != DrawResourceFlags::None;
        }
    }

    CHICANE_RENDERER String toString(Renderer::DrawResourceFlags inValue);
}
