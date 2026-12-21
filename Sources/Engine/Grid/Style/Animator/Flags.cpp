#include "Chicane/Grid/Style/Animator/Flags.hpp"

namespace Chicane
{
    String toString(Grid::StyleAnimatorFlags inValue)
    {
        switch (inValue)
        {
        case Grid::StyleAnimatorFlags::None:
            return "None";

        case Grid::StyleAnimatorFlags::HasPlayer:
            return "HasPlayer";

        default:
            return "";
        }
    }
}
