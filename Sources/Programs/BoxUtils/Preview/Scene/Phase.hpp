#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"

CH_ENUM()
enum class PreviewScenePhase : std::uint8_t
{
    Load,
    Warmup,
    Done
};
