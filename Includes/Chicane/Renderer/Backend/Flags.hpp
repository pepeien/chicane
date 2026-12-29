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
        enum class BackendFlags : std::uint8_t
        {
            None        = 0,
            PreviewPass = 1 << 0
        };

        inline constexpr BackendFlags operator|(BackendFlags inLeft, BackendFlags inRight)
        {
            return static_cast<BackendFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr BackendFlags operator&(BackendFlags inLeft, BackendFlags inRight)
        {
            return static_cast<BackendFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline BackendFlags& operator|=(BackendFlags& inLeft, BackendFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline BackendFlags& operator&=(BackendFlags& inLeft, BackendFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr BackendFlags operator~(BackendFlags inValue)
        {
            return static_cast<BackendFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(BackendFlags inFlags, BackendFlags inFlag)
        {
            return (inFlags & inFlag) != BackendFlags::None;
        }
    }

    CHICANE_RENDERER String toString(Renderer::BackendFlags inValue);
}
