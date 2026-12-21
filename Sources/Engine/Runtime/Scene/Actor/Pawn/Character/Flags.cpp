#include "Chicane/Runtime/Scene/Actor/Pawn/Character/Flags.hpp"

namespace Chicane
{
    String toString(CharacterFlags inValue)
    {
        switch (inValue)
        {
        case CharacterFlags::None:
            return "None";

        case CharacterFlags::Moving:
            return "Moving";

        default:
            return "";
        }
    }
}
