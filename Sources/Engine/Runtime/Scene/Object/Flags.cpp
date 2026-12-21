#include "Chicane/Runtime/Scene/Object/Flags.hpp"

namespace Chicane
{
    String toString(ObjectFlags inValue)
    {
        switch (inValue)
        {
        case ObjectFlags::None:
            return "None";

        case ObjectFlags::HasLoaded:
            return "HasLoaded";

        case ObjectFlags::CanTick:
            return "CanTick";

        case ObjectFlags::CanCollide:
            return "CanCollide";

        default:
            return "";
        }
    }
}
