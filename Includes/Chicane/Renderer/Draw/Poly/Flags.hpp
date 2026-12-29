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
        enum class DrawPolyFlags : std::uint8_t
        {
            None                = 0,
            OpaqueCoverage      = 1 << 0,
            TranslucentCoverage = 1 << 1
        };

        inline constexpr DrawPolyFlags operator|(DrawPolyFlags inLeft, DrawPolyFlags inRight)
        {
            return static_cast<DrawPolyFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr DrawPolyFlags operator&(DrawPolyFlags inLeft, DrawPolyFlags inRight)
        {
            return static_cast<DrawPolyFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline DrawPolyFlags& operator|=(DrawPolyFlags& inLeft, DrawPolyFlags inRight)
        {
            inLeft = inLeft | inRight;
            return inLeft;
        }

        inline DrawPolyFlags& operator&=(DrawPolyFlags& inLeft, DrawPolyFlags inRight)
        {
            inLeft = inLeft & inRight;
            return inLeft;
        }

        inline constexpr DrawPolyFlags operator~(DrawPolyFlags inValue)
        {
            return static_cast<DrawPolyFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DrawPolyFlags inFlags, DrawPolyFlags inFlag)
        {
            return (inFlags & inFlag) != DrawPolyFlags::None;
        }
    }

    CHICANE_RENDERER String toString(Renderer::DrawPolyFlags inValue);
}
