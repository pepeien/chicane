#include "Chicane/Drift/Tween/Flags.hpp"

namespace Chicane
{
    String toString(Drift::TweenFlags inValue)
    {
        switch (inValue)
        {
        case Drift::TweenFlags::None:
            return "None";

        case Drift::TweenFlags::Finished:
            return "Finished";

        default:
            return "";
        }
    }
}
