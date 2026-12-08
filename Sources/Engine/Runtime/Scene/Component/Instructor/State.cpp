#include "Chicane/Runtime/Scene/Component/Instructor/State.hpp"

namespace Chicane
{
    String toString(InstructorState inValue)
    {
        switch (inValue)
        {
        case InstructorState::Move:
            return "Move";

        case InstructorState::Patrol:
            return "Patrol";

        case InstructorState::Idle:
            return "Idle";

        default:
            return "";
        }
    }
}
