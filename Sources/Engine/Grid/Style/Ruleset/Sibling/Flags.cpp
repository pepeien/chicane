#include "Chicane/Grid/Style/Ruleset/Sibling/Flags.hpp"

namespace Chicane
{
    String toString(Grid::StyleSiblingFlags inValue)
    {
        switch (inValue)
        {
        case Grid::StyleSiblingFlags::None:
            return "None";

        case Grid::StyleSiblingFlags::OfType:
            return "OfType";

        case Grid::StyleSiblingFlags::FromEnd:
            return "FromEnd";

        default:
            return "";
        }
    }
}
