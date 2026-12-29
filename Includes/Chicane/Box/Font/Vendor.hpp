#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class FontVendor : std::uint8_t
        {
            Undefined, // N/A
            OpenType,  // .otf
            TrueType   // .ttf
        };
    }

    CHICANE_BOX String toString(Box::FontVendor inValue);
}
