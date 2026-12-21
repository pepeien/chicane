#include "Chicane/Runtime/Scene/Component/Instructor/Flags.hpp"

namespace Chicane
{
    String toString(InstructorFlags inValue)
    {
        switch (inValue)
        {
        case InstructorFlags::None:
            return "None";

        case InstructorFlags::PathDirty:
            return "PathDirty";

        default:
            return "";
        }
    }
}
