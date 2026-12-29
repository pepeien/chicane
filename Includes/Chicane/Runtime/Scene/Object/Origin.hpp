#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class ObjectOrigin : std::uint8_t
    {
        Native,
        Instance,
        Spawned,
        Transient
    };

    CHICANE_RUNTIME String toString(ObjectOrigin inValue);
}
