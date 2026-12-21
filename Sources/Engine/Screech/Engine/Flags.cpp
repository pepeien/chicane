#include "Chicane/Screech/Engine/Flags.hpp"

namespace Chicane
{
    String toString(Screech::EngineFlags inValue)
    {
        switch (inValue)
        {
        case Screech::EngineFlags::None:
            return "None";

        case Screech::EngineFlags::ContextInitialized:
            return "ContextInitialized";

        case Screech::EngineFlags::BackendInitialized:
            return "BackendInitialized";

        default:
            return "";
        }
    }
}
