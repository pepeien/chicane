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
        enum class InputSliderFlags : std::uint8_t
        {
            None    = 0,
            Sliding = 1 << 0,
            Edited  = 1 << 1
        };

        inline constexpr InputSliderFlags operator|(InputSliderFlags inLeft, InputSliderFlags inRight)
        {
            return static_cast<InputSliderFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr InputSliderFlags operator&(InputSliderFlags inLeft, InputSliderFlags inRight)
        {
            return static_cast<InputSliderFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline InputSliderFlags& operator|=(InputSliderFlags& inLeft, InputSliderFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline InputSliderFlags& operator&=(InputSliderFlags& inLeft, InputSliderFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr InputSliderFlags operator~(InputSliderFlags inValue)
        {
            return static_cast<InputSliderFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(InputSliderFlags inFlags, InputSliderFlags inFlag)
        {
            return (inFlags & inFlag) != InputSliderFlags::None;
        }
    }

    CHICANE_GRID String toString(Grid::InputSliderFlags inValue);
}
