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
        enum class InputColorFlags : std::uint8_t
        {
            None         = 0,
            PickingWheel = 1 << 0,
            PickingValue = 1 << 1
        };

        inline constexpr InputColorFlags operator|(InputColorFlags inLeft, InputColorFlags inRight)
        {
            return static_cast<InputColorFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr InputColorFlags operator&(InputColorFlags inLeft, InputColorFlags inRight)
        {
            return static_cast<InputColorFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline InputColorFlags& operator|=(InputColorFlags& inLeft, InputColorFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline InputColorFlags& operator&=(InputColorFlags& inLeft, InputColorFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr InputColorFlags operator~(InputColorFlags inValue)
        {
            return static_cast<InputColorFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(InputColorFlags inFlags, InputColorFlags inFlag)
        {
            return (inFlags & inFlag) != InputColorFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::InputColorFlags inValue);
}
