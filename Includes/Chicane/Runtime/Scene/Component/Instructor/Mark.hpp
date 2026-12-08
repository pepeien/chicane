#pragma once

#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstructorMark
    {
    public:
        Vec3   point   = Vec3::sZero();
        String actorId = String::sEmpty();
    };
}
