#include "Chicane/Screech/Device/Flags.hpp"

namespace Chicane
{
    String toString(Screech::DeviceFlags inValue)
    {
        switch (inValue)
        {
        case Screech::DeviceFlags::None:
            return "None";

        case Screech::DeviceFlags::SystemDefault:
            return "SystemDefault";

        default:
            return "";
        }
    }
}
