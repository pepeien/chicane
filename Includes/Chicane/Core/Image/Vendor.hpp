#pragma once

#include "Chicane/Core.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class ImageVendor : std::uint8_t
    {
        Undefined, // N/A
        Jpg,       // .jpg | .jpeg
        Png,       // .png
        Gif,       // .gif
        Hdr,       // .hdr
    };

    CHICANE_CORE String toString(ImageVendor inValue);
}