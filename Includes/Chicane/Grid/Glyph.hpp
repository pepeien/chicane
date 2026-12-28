#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Glyph
        {
        public:
            char32_t code    = 0;

            float    advance = 0.0f;
        };
    }
}
