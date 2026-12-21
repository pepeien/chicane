#include "Chicane/Grid/Component/Input/Text/Flags.hpp"

namespace Chicane
{
    String toString(Grid::InputTextFlags inValue)
    {
        switch (inValue)
        {
        case Grid::InputTextFlags::None:
            return "None";

        case Grid::InputTextFlags::Edited:
            return "Edited";

        case Grid::InputTextFlags::Selecting:
            return "Selecting";

        default:
            return "";
        }
    }
}
