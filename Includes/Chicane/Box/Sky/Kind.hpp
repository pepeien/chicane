#pragma once

#include <cstdint>

#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class SkyKind : std::uint8_t
        {
            Cube,
            Panorama
        };
    }

    CHICANE_BOX String toString(Box::SkyKind inValue);
}
