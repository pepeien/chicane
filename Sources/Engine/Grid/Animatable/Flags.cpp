#include "Chicane/Grid/Animatable/Flags.hpp"

namespace Chicane
{
    String toString(Grid::AnimatableFlags inValue)
    {
        switch (inValue)
        {
        case Grid::AnimatableFlags::None:
            return "None";

        case Grid::AnimatableFlags::AnimationReady:
            return "AnimationReady";

        case Grid::AnimatableFlags::ReplayingAnimation:
            return "ReplayingAnimation";

        default:
            return "";
        }
    }
}
