#include "Chicane/Runtime/Scene/Component/Sound/Flags.hpp"

namespace Chicane
{
    String toString(SoundComponentFlags inValue)
    {
        switch (inValue)
        {
        case SoundComponentFlags::None:
            return "None";

        case SoundComponentFlags::Loaded:
            return "Loaded";

        default:
            return "";
        }
    }
}
