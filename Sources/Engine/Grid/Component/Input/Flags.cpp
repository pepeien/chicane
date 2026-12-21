#include "Chicane/Grid/Component/Input/Flags.hpp"

namespace Chicane
{
    String toString(Grid::InputFlags inValue)
    {
        switch (inValue)
        {
        case Grid::InputFlags::None:
            return "None";

        case Grid::InputFlags::Edited:
            return "Edited";

        default:
            return "";
        }
    }
}
