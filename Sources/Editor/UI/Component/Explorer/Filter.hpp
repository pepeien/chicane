#pragma once

#include <cstdint>

#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Reflection.hpp>

namespace Editor
{
    CH_ENUM()
    enum class ExplorerFilter : std::uint8_t
    {
        All,
        Folders,
        Files
    };

    Chicane::String toString(ExplorerFilter inValue);
}
