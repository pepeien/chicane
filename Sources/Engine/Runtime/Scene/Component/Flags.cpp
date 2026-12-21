#include "Chicane/Runtime/Scene/Component/Flags.hpp"

namespace Chicane
{
    String toString(SceneComponentFlags inValue)
    {
        switch (inValue)
        {
        case SceneComponentFlags::None:
            return "None";

        case SceneComponentFlags::Active:
            return "Active";

        default:
            return "";
        }
    }
}
