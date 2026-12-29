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
        enum class InputFlags : std::uint8_t
        {
            None   = 0,
            Edited = 1 << 0
        };

        inline constexpr InputFlags operator|(InputFlags inLeft, InputFlags inRight)
        {
            return static_cast<InputFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr InputFlags operator&(InputFlags inLeft, InputFlags inRight)
        {
            return static_cast<InputFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline InputFlags& operator|=(InputFlags& inLeft, InputFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline InputFlags& operator&=(InputFlags& inLeft, InputFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr InputFlags operator~(InputFlags inValue)
        {
            return static_cast<InputFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(InputFlags inFlags, InputFlags inFlag)
        {
            return (inFlags & inFlag) != InputFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::InputFlags inValue);
}
