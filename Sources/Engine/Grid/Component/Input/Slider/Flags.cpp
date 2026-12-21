#include "Chicane/Grid/Component/Input/Slider/Flags.hpp"

namespace Chicane
{
    String toString(Grid::InputSliderFlags inValue)
    {
        switch (inValue)
        {
        case Grid::InputSliderFlags::None:
            return "None";

        case Grid::InputSliderFlags::Sliding:
            return "Sliding";

        case Grid::InputSliderFlags::Edited:
            return "Edited";

        default:
            return "";
        }
    }
}
