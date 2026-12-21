#include "Chicane/Grid/Component/ScrollBar/Flags.hpp"

namespace Chicane
{
    String toString(Grid::ScrollBarFlags inValue)
    {
        switch (inValue)
        {
        case Grid::ScrollBarFlags::None:
            return "None";

        case Grid::ScrollBarFlags::Visible:
            return "Visible";

        case Grid::ScrollBarFlags::Dragging:
            return "Dragging";

        default:
            return "";
        }
    }
}
