#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include "PendingWrite/Kind.hpp"

namespace Chicane
{
    namespace Kerb
    {
        struct PendingWrite
        {
        public:
            PendingWriteKind kind     = PendingWriteKind::Velocity;
            JPH::BodyID      id       = JPH::BodyID();
            JPH::Vec3        vector   = JPH::Vec3::sZero();
            JPH::Vec3        location = JPH::Vec3::sZero();
        };
    }
}
