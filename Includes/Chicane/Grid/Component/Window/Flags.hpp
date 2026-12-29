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
        enum class WindowFlags : std::uint8_t
        {
            None      = 0,
            Grabbable = 1 << 0,
            Resizable = 1 << 1,
            Moving    = 1 << 2,
            HasExtent = 1 << 3
        };

        inline constexpr WindowFlags operator|(WindowFlags inLeft, WindowFlags inRight)
        {
            return static_cast<WindowFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr WindowFlags operator&(WindowFlags inLeft, WindowFlags inRight)
        {
            return static_cast<WindowFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline WindowFlags& operator|=(WindowFlags& inLeft, WindowFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline WindowFlags& operator&=(WindowFlags& inLeft, WindowFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr WindowFlags operator~(WindowFlags inValue)
        {
            return static_cast<WindowFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(WindowFlags inFlags, WindowFlags inFlag)
        {
            return (inFlags & inFlag) != WindowFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::WindowFlags inValue);
}
