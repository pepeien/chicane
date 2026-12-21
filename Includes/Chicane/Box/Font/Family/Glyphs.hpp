#pragma once

#include <unordered_map>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Font/Glyph.hpp"

namespace Chicane
{
    namespace Box
    {
        using FontFamilyGlyphs   = std::unordered_map<char32_t, FontGlyph>;
        using FontFamilyKernings = std::unordered_map<std::uint64_t, float>;
    }
}
