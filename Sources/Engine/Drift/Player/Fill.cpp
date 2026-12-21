#include "Chicane/Drift/Player/Fill.hpp"

namespace Chicane
{
    String toString(Drift::PlayerFill inValue)
    {
        switch (inValue)
        {
        case Drift::PlayerFill::None:
            return "None";

        case Drift::PlayerFill::Backwards:
            return "Backwards";

        case Drift::PlayerFill::Forwards:
            return "Forwards";

        default:
            return "";
        }
    }
}
