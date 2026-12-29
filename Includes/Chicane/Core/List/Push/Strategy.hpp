#pragma once

#include <cstdint>

#include "Chicane/Core.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    CH_ENUM()
    enum class ListPushStrategy : std::uint8_t
    {
        Front,
        Back,
        Before,
        After,
        Replace
    };

    CHICANE_CORE String toString(ListPushStrategy inValue);
}