#pragma once

#include <cstdint>

namespace Chicane
{
    namespace Kerb
    {
        enum class PendingWriteKind : std::uint8_t
        {
            Velocity,
            HorizontalVelocity,
            Impulse
        };
    }
}
