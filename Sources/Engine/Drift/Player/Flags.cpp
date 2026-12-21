#include "Chicane/Drift/Player/Flags.hpp"

namespace Chicane
{
    String toString(Drift::PlayerFlags inValue)
    {
        switch (inValue)
        {
        case Drift::PlayerFlags::None:
            return "None";

        case Drift::PlayerFlags::Finished:
            return "Finished";

        default:
            return "";
        }
    }
}
