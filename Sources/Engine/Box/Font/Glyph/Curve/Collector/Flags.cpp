#include "Chicane/Box/Font/Glyph/Curve/Collector/Flags.hpp"

namespace Chicane
{
    String toString(Box::FontGlyphCurveCollectorFlags inValue)
    {
        switch (inValue)
        {
        case Box::FontGlyphCurveCollectorFlags::None:
            return "None";

        case Box::FontGlyphCurveCollectorFlags::Open:
            return "Open";

        default:
            return "";
        }
    }
}
