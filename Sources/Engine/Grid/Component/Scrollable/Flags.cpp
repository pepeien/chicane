#include "Chicane/Grid/Component/Scrollable/Flags.hpp"

namespace Chicane
{
    String toString(Grid::ScrollableFlags inValue)
    {
        switch (inValue)
        {
        case Grid::ScrollableFlags::None:
            return "None";

        case Grid::ScrollableFlags::HasVirtualContent:
            return "HasVirtualContent";

        case Grid::ScrollableFlags::ReserveHorizontalBar:
            return "ReserveHorizontalBar";

        case Grid::ScrollableFlags::ReserveVerticalBar:
            return "ReserveVerticalBar";

        default:
            return "";
        }
    }
}
