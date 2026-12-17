#pragma once

#include <cstdint>

namespace Chicane
{
    enum class TransportState : std::uint8_t
    {
        Play = 0,
        Pause,
        Stop
    };

    enum class TransportSystem : std::uint8_t
    {
        All = 0,
        Scene,
        Physics,
        Animation,
        Audio,
        UI
    };
}
