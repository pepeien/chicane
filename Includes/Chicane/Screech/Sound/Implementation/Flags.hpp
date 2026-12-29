#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Screech.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Screech
    {
        CH_ENUM(Flags)
        enum class SoundImplementationFlags : std::uint8_t
        {
            None       = 0,
            HasDecoder = 1 << 0,
            HasSound   = 1 << 1
        };

        inline constexpr SoundImplementationFlags operator|(
            SoundImplementationFlags inLeft, SoundImplementationFlags inRight
        )
        {
            return static_cast<SoundImplementationFlags>(
                static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
            );
        }

        inline constexpr SoundImplementationFlags operator&(
            SoundImplementationFlags inLeft, SoundImplementationFlags inRight
        )
        {
            return static_cast<SoundImplementationFlags>(
                static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
            );
        }

        inline SoundImplementationFlags& operator|=(SoundImplementationFlags& inLeft, SoundImplementationFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline SoundImplementationFlags& operator&=(SoundImplementationFlags& inLeft, SoundImplementationFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr SoundImplementationFlags operator~(SoundImplementationFlags inValue)
        {
            return static_cast<SoundImplementationFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(SoundImplementationFlags inFlags, SoundImplementationFlags inFlag)
        {
            return (inFlags & inFlag) != SoundImplementationFlags::None;
        }
    }

    CHICANE_SCREECH String toString(Screech::SoundImplementationFlags inValue);
}
