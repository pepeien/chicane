#include "Chicane/Runtime/Tool/Flags.hpp"

namespace Chicane
{
    String toString(ToolFlags inValue)
    {
        switch (inValue)
        {
        case ToolFlags::None:
            return "None";

        case ToolFlags::Guest:
            return "Guest";

        default:
            return "";
        }
    }
}
