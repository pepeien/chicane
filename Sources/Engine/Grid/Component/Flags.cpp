#include "Chicane/Grid/Component/Flags.hpp"

namespace Chicane
{
    String toString(Grid::ComponentFlags inValue)
    {
        switch (inValue)
        {
        case Grid::ComponentFlags::None:
            return "None";

        case Grid::ComponentFlags::DescendantPaintDirty:
            return "DescendantPaintDirty";

        case Grid::ComponentFlags::CommandsDirty:
            return "CommandsDirty";

        case Grid::ComponentFlags::HasOwnStyle:
            return "HasOwnStyle";

        case Grid::ComponentFlags::DeferFlowPosition:
            return "DeferFlowPosition";

        case Grid::ComponentFlags::FlowDirty:
            return "FlowDirty";

        default:
            return "";
        }
    }
}
