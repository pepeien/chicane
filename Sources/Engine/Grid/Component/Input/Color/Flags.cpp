#include "Chicane/Grid/Component/Input/Color/Flags.hpp"

namespace Chicane
{
    String toString(Grid::InputColorFlags inValue)
    {
        switch (inValue)
        {
        case Grid::InputColorFlags::None:
            return "None";

        case Grid::InputColorFlags::PickingWheel:
            return "PickingWheel";

        case Grid::InputColorFlags::PickingValue:
            return "PickingValue";

        default:
            return "";
        }
    }
}
