#pragma once

#include <cstdint>
#include <vector>

namespace Chicane
{
    namespace Navigation
    {
        struct Grid
        {
        public:
            int                       width    = 0;
            int                       height   = 0;
            float                     cellSize = 1.0f;
            float                     originX  = 0.0f;
            float                     originY  = 0.0f;
            std::vector<std::uint8_t> blocked  = {};
        };
    }
}
