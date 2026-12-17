#pragma once

#include <cstdint>

namespace Chicane
{
    enum class DirectorSession : std::uint8_t
    {
        Stopped = 0,
        Playing,
        Paused
    };
}
