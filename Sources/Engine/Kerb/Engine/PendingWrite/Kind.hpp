#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Kerb
    {
        CH_ENUM()
        enum class PendingWriteKind : std::uint8_t
        {
            Velocity,
            HorizontalVelocity,
            Impulse
        };
    }
}
