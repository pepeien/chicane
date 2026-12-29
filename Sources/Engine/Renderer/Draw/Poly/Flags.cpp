#include "Chicane/Renderer/Draw/Poly/Flags.hpp"

namespace Chicane
{
    String toString(Renderer::DrawPolyFlags inValue)
    {
        switch (inValue)
        {
        case Renderer::DrawPolyFlags::None:
            return "None";

        case Renderer::DrawPolyFlags::OpaqueCoverage:
            return "OpaqueCoverage";

        case Renderer::DrawPolyFlags::TranslucentCoverage:
            return "TranslucentCoverage";

        default:
            return "";
        }
    }
}
