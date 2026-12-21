#include "Chicane/Runtime/Scene/Component/Physics/Flags.hpp"

namespace Chicane
{
    String toString(PhysicsFlags inValue)
    {
        switch (inValue)
        {
        case PhysicsFlags::None:
            return "None";

        case PhysicsFlags::SyncingBody:
            return "SyncingBody";

        case PhysicsFlags::PullingActor:
            return "PullingActor";

        default:
            return "";
        }
    }
}
