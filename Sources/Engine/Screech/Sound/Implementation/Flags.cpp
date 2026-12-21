#include "Chicane/Screech/Sound/Implementation/Flags.hpp"

namespace Chicane
{
    String toString(Screech::SoundImplementationFlags inValue)
    {
        switch (inValue)
        {
        case Screech::SoundImplementationFlags::None:
            return "None";

        case Screech::SoundImplementationFlags::HasDecoder:
            return "HasDecoder";

        case Screech::SoundImplementationFlags::HasSound:
            return "HasSound";

        default:
            return "";
        }
    }
}
