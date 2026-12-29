#pragma once

#include <cstdint>

#include "Chicane/Core.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    CH_ENUM(Flags)
    enum class WindowStatus : std::uint8_t
    {
        None           = 0,
        Focused        = 1 << 0,
        FocusesOnClick = 1 << 1,
        WantsClose     = 1 << 2,
        Resizable      = 1 << 3,
        Minimized      = 1 << 4,
        FillMaximized  = 1 << 5
    };

    inline constexpr WindowStatus operator|(WindowStatus inLeft, WindowStatus inRight)
    {
        return static_cast<WindowStatus>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr WindowStatus operator&(WindowStatus inLeft, WindowStatus inRight)
    {
        return static_cast<WindowStatus>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline WindowStatus& operator|=(WindowStatus& inLeft, WindowStatus inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline WindowStatus& operator&=(WindowStatus& inLeft, WindowStatus inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr WindowStatus operator~(WindowStatus inValue)
    {
        return static_cast<WindowStatus>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(WindowStatus inStatus, WindowStatus inFlag)
    {
        return (inStatus & inFlag) != WindowStatus::None;
    }

    CHICANE_CORE String toString(WindowStatus inValue);
}
