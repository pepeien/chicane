#include "Chicane/Runtime/Scene/Script/Flags.hpp"

namespace Chicane
{
    String toString(SceneScriptFlags inValue)
    {
        switch (inValue)
        {
        case SceneScriptFlags::None:
            return "None";

        case SceneScriptFlags::Closing:
            return "Closing";

        default:
            return "";
        }
    }
}
