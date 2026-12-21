#include "Chicane/Runtime/Scene/Flags.hpp"

namespace Chicane
{
    String toString(SceneFlags inValue)
    {
        switch (inValue)
        {
        case SceneFlags::None:
            return "None";

        case SceneFlags::Loaded:
            return "Loaded";

        default:
            return "";
        }
    }
}
