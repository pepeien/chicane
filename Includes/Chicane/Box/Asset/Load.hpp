#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Box.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        CH_ENUM()
        enum class AssetLoad : std::uint8_t
        {
            Header,
            Preview,
            Full
        };
    }

    CHICANE_BOX String toString(Box::AssetLoad inValue);
}
