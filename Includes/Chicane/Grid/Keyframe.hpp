#pragma once

#include <unordered_map>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Keyframe
        {
        public:
            float                              offset = 0.0f;

            std::unordered_map<String, String> properties;
        };
    }
}
