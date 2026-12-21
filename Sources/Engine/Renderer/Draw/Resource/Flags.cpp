#include "Chicane/Renderer/Draw/Resource/Flags.hpp"

namespace Chicane
{
    String toString(Renderer::DrawResourceFlags inValue)
    {
        switch (inValue)
        {
        case Renderer::DrawResourceFlags::None:
            return "None";

        case Renderer::DrawResourceFlags::Dirty:
            return "Dirty";

        case Renderer::DrawResourceFlags::Volatile:
            return "Volatile";

        default:
            return "";
        }
    }
}
