#include "Chicane/Core/Window/Status.hpp"

namespace Chicane
{
    String toString(WindowStatus inValue)
    {
        switch (inValue)
        {
        case WindowStatus::None:
            return "None";

        case WindowStatus::Focused:
            return "Focused";

        case WindowStatus::FocusesOnClick:
            return "FocusesOnClick";

        case WindowStatus::WantsClose:
            return "WantsClose";

        case WindowStatus::Resizable:
            return "Resizable";

        case WindowStatus::Minimized:
            return "Minimized";

        case WindowStatus::FillMaximized:
            return "FillMaximized";

        default:
            return "";
        }
    }
}
