#include "Chicane/Grid/Size/Direction.hpp"

namespace Chicane
{
    String toString(Grid::SizeDirection inValue)
    {
        switch (inValue)
        {
        case Grid::SizeDirection::Vertical:
            return "Vertical";

        case Grid::SizeDirection::Horizontal:
            return "Horizontal";

        default:
            return "";
        }
    }
}
