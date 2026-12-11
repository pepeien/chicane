#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Core/Math/Vec/Vec3.hpp"

namespace Chicane
{
    struct SceneEventCandidate
    {
    public:
        Vec3                       position = Vec3::sZero();
        std::vector<std::uint64_t> tokens   = {};
    };
}
