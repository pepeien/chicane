#include "Chicane/Renderer/Backend/Flags.hpp"

namespace Chicane
{
    String toString(Renderer::BackendFlags inValue)
    {
        switch (inValue)
        {
        case Renderer::BackendFlags::None:
            return "None";

        case Renderer::BackendFlags::PreviewPass:
            return "PreviewPass";

        default:
            return "";
        }
    }
}
