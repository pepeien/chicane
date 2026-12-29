#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class TransportState : std::uint8_t
    {
        Play = 0,
        Pause,
        Stop
    };

    CH_ENUM(Flags)
    enum class TransportSystem : std::uint8_t
    {
        Scene     = 1 << 0,
        Physics   = 1 << 1,
        Animation = 1 << 2,
        Audio     = 1 << 3,
        UI        = 1 << 4,
        All       = (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3) | (1 << 4)
    };

    inline constexpr TransportSystem operator|(TransportSystem inLeft, TransportSystem inRight)
    {
        return static_cast<TransportSystem>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr TransportSystem operator&(TransportSystem inLeft, TransportSystem inRight)
    {
        return static_cast<TransportSystem>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    CHICANE_RUNTIME String toString(TransportState inValue);
    CHICANE_RUNTIME String toString(TransportSystem inValue);
}
