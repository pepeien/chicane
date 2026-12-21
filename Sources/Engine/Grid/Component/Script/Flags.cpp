#include "Chicane/Grid/Component/Script/Flags.hpp"

namespace Chicane
{
    String toString(Grid::ComponentScriptFlags inValue)
    {
        switch (inValue)
        {
        case Grid::ComponentScriptFlags::None:
            return "None";

        case Grid::ComponentScriptFlags::Closing:
            return "Closing";

        default:
            return "";
        }
    }
}
