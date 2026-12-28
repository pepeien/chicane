#pragma once

#include <cstdint>

namespace Chicane
{
    namespace Grid
    {
        using Dirty = std::uint8_t;

        namespace DirtyBit
        {
            constexpr Dirty Bind       = 1 << 0;
            constexpr Dirty Style      = 1 << 1;
            constexpr Dirty Layout     = 1 << 2;
            constexpr Dirty Paint      = 1 << 3;

            constexpr Dirty BindDesc   = 1 << 4;
            constexpr Dirty StyleDesc  = 1 << 5;
            constexpr Dirty LayoutDesc = 1 << 6;
            constexpr Dirty PaintDesc  = 1 << 7;

            constexpr Dirty Self = Bind | Style | Layout | Paint;
            constexpr Dirty Desc = BindDesc | StyleDesc | LayoutDesc | PaintDesc;
            constexpr Dirty All  = Self | Desc;
        }
    }
}
