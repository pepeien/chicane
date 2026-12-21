#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"
#include "Chicane/Runtime/Scene/SpatialCell.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME SceneSpatial
    {
    public:
        float                                                   cellSize = 64.0f;
        std::unordered_map<std::uint64_t, SceneSpatialCell>     cells;
        std::unordered_map<Object*, std::vector<std::uint64_t>> objectCells;
        std::vector<std::uint64_t>                              cellKeys;
    };
}
