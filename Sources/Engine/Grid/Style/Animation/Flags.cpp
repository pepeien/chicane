#include "Chicane/Grid/Style/Animation/Flags.hpp"

namespace Chicane
{
    String toString(Grid::StyleAnimationFlags inValue)
    {
        switch (inValue)
        {
        case Grid::StyleAnimationFlags::None:
            return "None";

        case Grid::StyleAnimationFlags::Reverse:
            return "Reverse";

        case Grid::StyleAnimationFlags::Alternate:
            return "Alternate";

        case Grid::StyleAnimationFlags::Paused:
            return "Paused";

        case Grid::StyleAnimationFlags::FillForwards:
            return "FillForwards";

        case Grid::StyleAnimationFlags::FillBackwards:
            return "FillBackwards";

        default:
            return "";
        }
    }
}
