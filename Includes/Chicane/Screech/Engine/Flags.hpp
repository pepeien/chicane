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
        enum class EngineFlags : std::uint8_t
        {
            None               = 0,
            ContextInitialized = 1 << 0,
            BackendInitialized = 1 << 1
        };

        inline constexpr EngineFlags operator|(EngineFlags inLeft, EngineFlags inRight)
        {
            return static_cast<EngineFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
        }

        inline constexpr EngineFlags operator&(EngineFlags inLeft, EngineFlags inRight)
        {
            return static_cast<EngineFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
        }

        inline EngineFlags& operator|=(EngineFlags& inLeft, EngineFlags inRight)
        {
            inLeft = inLeft | inRight;

            return inLeft;
        }

        inline EngineFlags& operator&=(EngineFlags& inLeft, EngineFlags inRight)
        {
            inLeft = inLeft & inRight;

            return inLeft;
        }

        inline constexpr EngineFlags operator~(EngineFlags inValue)
        {
            return static_cast<EngineFlags>(~static_cast<std::uint8_t>(inValue));
        }

        inline constexpr bool has(EngineFlags inFlags, EngineFlags inFlag)
        {
            return (inFlags & inFlag) != EngineFlags::None;
        }
    }

    CHICANE_SCREECH String toString(Screech::EngineFlags inValue);
}
