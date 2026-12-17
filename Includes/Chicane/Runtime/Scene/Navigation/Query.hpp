#pragma once

#include "Chicane/Core/Math/Vec/Vec3.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"

namespace Chicane
{

    namespace Navigation
    {
        struct CHICANE_RUNTIME Query
        {

        public:
            Vec3          from            = Vec3::sZero();
            Vec3          to              = Vec3::sZero();
            float         cellSize        = 1.0f;
            float         agentRadius     = 0.35f;
            float         agentHalfHeight = 1.0f;
            const Object* ignored         = nullptr;
        };
    }
}
