#pragma once

#include "Chicane/Core/Math/Vec/Vec3.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME PhysicsSync
    {
    public:
        Vec3 scale               = Vec3::sOne();
        Vec3 localSize           = Vec3::sZero();
        Vec3 relativeTranslation = Vec3::sZero();
        Vec3 relativeRotation    = Vec3::sZero();
        Vec3 parentTranslation   = Vec3::sZero();
        Vec3 parentRotation      = Vec3::sZero();
        Vec3 actorToBody         = Vec3::sZero();
    };
}
