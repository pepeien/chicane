#include "Chicane/Box/Texture/Flags.hpp"

namespace Chicane
{
    String toString(Box::TextureFlags inValue)
    {
        switch (inValue)
        {
        case Box::TextureFlags::None:
            return "None";

        case Box::TextureFlags::Normal:
            return "Normal";

        default:
            return "";
        }
    }
}
