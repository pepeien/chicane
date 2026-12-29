#include "Chicane/Renderer/Draw/Texture/Flags.hpp"

namespace Chicane
{
    String toString(Renderer::DrawTextureFlags inValue)
    {
        switch (inValue)
        {
        case Renderer::DrawTextureFlags::None:
            return "None";

        case Renderer::DrawTextureFlags::OpaqueAlpha:
            return "OpaqueAlpha";

        case Renderer::DrawTextureFlags::TranslucentAlpha:
            return "TranslucentAlpha";

        case Renderer::DrawTextureFlags::OpaqueMask:
            return "OpaqueMask";

        case Renderer::DrawTextureFlags::TranslucentMask:
            return "TranslucentMask";

        default:
            return "";
        }
    }
}
