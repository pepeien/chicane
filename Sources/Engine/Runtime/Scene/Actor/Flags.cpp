#include "Chicane/Runtime/Scene/Actor/Flags.hpp"

namespace Chicane
{
    String toString(ActorFlags inValue)
    {
        switch (inValue)
        {
        case ActorFlags::None:
            return "None";

        case ActorFlags::CanCollide:
            return "CanCollide";

        default:
            return "";
        }
    }
}
