#include "Chicane/Runtime/Scene/Component/Mesh/Rendering.hpp"
#include "Chicane/Runtime/Scene/Component/Mesh/Rendering.reflected.hpp"

namespace Chicane
{
    String toString(MeshRendering inValue)
    {
        if (inValue == MeshRendering::None)
        {
            return "None";
        }

        String result;
        auto   append = [&result](const char* inName)
        {
            if (!result.isEmpty())
            {
                result.append(" | ");
            }

            result.append(inName);
        };

        if (has(inValue, MeshRendering::Uncullable))
        {
            append("Uncullable");
        }

        if (has(inValue, MeshRendering::Depthless))
        {
            append("Depthless");
        }

        if (has(inValue, MeshRendering::OwnerVisible))
        {
            append("OwnerVisible");
        }

        if (has(inValue, MeshRendering::OwnerInvisible))
        {
            append("OwnerInvisible");
        }

        return result;
    }
}
