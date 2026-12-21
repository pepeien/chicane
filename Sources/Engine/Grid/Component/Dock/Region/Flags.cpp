#include "Chicane/Grid/Component/Dock/Region/Flags.hpp"

namespace Chicane
{
    String toString(Grid::DockRegionFlags inValue)
    {
        switch (inValue)
        {
        case Grid::DockRegionFlags::None:
            return "None";

        case Grid::DockRegionFlags::CanResize:
            return "CanResize";

        default:
            return "";
        }
    }
}
