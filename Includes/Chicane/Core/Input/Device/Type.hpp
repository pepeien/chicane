#pragma once

#include <cstdint>

#include "Chicane/Core.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Input
    {
        CH_ENUM()
        enum class DeviceType : std::uint8_t
        {
            Gamepad,
            Keyboard,
            Mouse
        };
    }

    CHICANE_CORE String toString(Input::DeviceType inValue);
}
