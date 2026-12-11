#pragma once

#include <vector>

#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/String.hpp"

#include "Candidate.hpp"

namespace Chicane
{
    struct SceneEventSnapshot
    {
    public:
        String                           name       = String::sEmpty();
        String                           data       = String::sEmpty();
        String                           sourceId   = String::sEmpty();
        Vec3                             source     = Vec3::sZero();
        float                            minRange   = 0.0f;
        float                            maxRange   = 0.0f;
        std::vector<SceneEventCandidate> candidates = {};
    };
}
