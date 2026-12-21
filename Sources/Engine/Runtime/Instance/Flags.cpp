#include "Chicane/Runtime/Instance/Flags.hpp"

namespace Chicane
{
    String toString(InstanceFlags inValue)
    {
        switch (inValue)
        {
        case InstanceFlags::None:
            return "None";

        case InstanceFlags::Started:
            return "Started";

        default:
            return "";
        }
    }
}
