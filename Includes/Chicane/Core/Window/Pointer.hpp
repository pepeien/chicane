#pragma once

#include <array>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Window/Cursor.hpp"

namespace Chicane
{
    using WindowCursors = std::array<void*, static_cast<std::size_t>(WindowCursor::Count)>;

    struct CHICANE_CORE WindowPointer
    {
    public:
        WindowCursor  cursor        = WindowCursor::Default;
        WindowCursors cursors       = {};
        Bounds2D      clip          = {};
        bool          bMouseClipped = false;
    };
}
