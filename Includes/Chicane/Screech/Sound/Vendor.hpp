#pragma once

#include <cstdint>

#include "Chicane/Screech.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Screech
    {
        // Extracted from `miniaudio/ma_backend`
        CH_ENUM()
        enum class SoundVendor : std::uint8_t
        {
            WASAPI,
            DirectSound,
            WinMM,
            CoreAudio,
            Sndio,
            Audio4,
            OSS,
            PulseAudio,
            ALSA,
            JACK,
            AAudio,
            OpenSL,
            WebAudio,
            Custom, /* <-- Custom backend, with callbacks defined by the context
                       config. */
            Null    /* <-- Must always be the last item. Lowest priority, and used
                       as the terminator for backend enumeration. */
        };
    }

    CHICANE_SCREECH String toString(Screech::SoundVendor inValue);
}
