#include "Chicane/Grid/Component/Dock/Panel/Flags.hpp"

namespace Chicane
{
    String toString(Grid::DockPanelFlags inValue)
    {
        switch (inValue)
        {
        case Grid::DockPanelFlags::None:
            return "None";

        case Grid::DockPanelFlags::Resizable:
            return "Resizable";

        case Grid::DockPanelFlags::Grabbable:
            return "Grabbable";

        default:
            return "";
        }
    }
}
