#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME SceneEvent
    {
    public:
        String name     = String::sEmpty();
        String data     = String::sEmpty();
        String sourceId = String::sEmpty();
        float  distance = 0.0f;
    };
}
