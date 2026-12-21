#include "Chicane/Box/Model/Gltf/Primitive/Flags.hpp"

namespace Chicane
{
    String toString(Box::ModelGltf::PrimitiveFlags inValue)
    {
        switch (inValue)
        {
        case Box::ModelGltf::PrimitiveFlags::None:
            return "None";

        case Box::ModelGltf::PrimitiveFlags::HasNormals:
            return "HasNormals";

        case Box::ModelGltf::PrimitiveFlags::HasUvs:
            return "HasUvs";

        case Box::ModelGltf::PrimitiveFlags::HasTangents:
            return "HasTangents";

        default:
            return "";
        }
    }
}
