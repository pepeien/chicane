#include "Chicane/Grid/Component/Dock/Drag/Flags.hpp"

namespace Chicane
{
    String toString(Grid::DockDragFlags inValue)
    {
        switch (inValue)
        {
        case Grid::DockDragFlags::None:
            return "None";

        case Grid::DockDragFlags::Active:
            return "Active";

        default:
            return "";
        }
    }
}
