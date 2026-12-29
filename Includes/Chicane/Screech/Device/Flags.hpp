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
        enum class DeviceFlags : std::uint8_t
        {
            None          = 0,
            SystemDefault = 1 << 0
        };

        inline constexpr DeviceFlags operator|(DeviceFlags inLeft, DeviceFlags inRight)
        {
            return static_cast<DeviceFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr DeviceFlags operator&(DeviceFlags inLeft, DeviceFlags inRight)
        {
            return static_cast<DeviceFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline DeviceFlags& operator|=(DeviceFlags& inLeft, DeviceFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline DeviceFlags& operator&=(DeviceFlags& inLeft, DeviceFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr DeviceFlags operator~(DeviceFlags inValue)
        {
            return static_cast<DeviceFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(DeviceFlags inFlags, DeviceFlags inFlag)
        {
            return (inFlags & inFlag) != DeviceFlags::None;
        }
    }

    CHICANE_SCREECH String toString(Screech::DeviceFlags inValue);
}
