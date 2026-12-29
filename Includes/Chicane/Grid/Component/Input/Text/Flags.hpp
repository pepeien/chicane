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
        enum class InputTextFlags : std::uint8_t
        {
            None      = 0,
            Edited    = 1 << 0,
            Selecting = 1 << 1
        };

        inline constexpr InputTextFlags operator|(InputTextFlags inLeft, InputTextFlags inRight)
        {
            return static_cast<InputTextFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr InputTextFlags operator&(InputTextFlags inLeft, InputTextFlags inRight)
        {
            return static_cast<InputTextFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline InputTextFlags& operator|=(InputTextFlags& inLeft, InputTextFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline InputTextFlags& operator&=(InputTextFlags& inLeft, InputTextFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr InputTextFlags operator~(InputTextFlags inValue)
        {
            return static_cast<InputTextFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(InputTextFlags inFlags, InputTextFlags inFlag)
        {
            return (inFlags & inFlag) != InputTextFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::InputTextFlags inValue);
}
