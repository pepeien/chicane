#include "Chicane/Grid/Component/View/Flags.hpp"

namespace Chicane
{
    String toString(Grid::ViewFlags inValue)
    {
        switch (inValue)
        {
        case Grid::ViewFlags::None:
            return "None";

        case Grid::ViewFlags::AdvanceTicks:
            return "AdvanceTicks";

        default:
            return "";
        }
    }
}
