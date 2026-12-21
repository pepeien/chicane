#include "Chicane/Grid/Component/Window/Flags.hpp"

namespace Chicane
{
    String toString(Grid::WindowFlags inValue)
    {
        switch (inValue)
        {
        case Grid::WindowFlags::None:
            return "None";

        case Grid::WindowFlags::Grabbable:
            return "Grabbable";

        case Grid::WindowFlags::Resizable:
            return "Resizable";

        case Grid::WindowFlags::Moving:
            return "Moving";

        case Grid::WindowFlags::HasExtent:
            return "HasExtent";

        default:
            return "";
        }
    }
}
