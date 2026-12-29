#pragma once

#include <cstdint>

#include "Chicane/Screech.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Screech
    {
        CH_ENUM()
        enum class SoundStatus : std::uint8_t
        {
            Playing,
            Paused,
            Stopped
        };
    }

    CHICANE_SCREECH String toString(Screech::SoundStatus inValue);
}
