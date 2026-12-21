#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Window/Cursor.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/View/InputQueue.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        struct CHICANE_GRID ViewInteraction
        {
        public:
            // Target
            Component*                      hovered  = nullptr;
            Component*                      focused  = nullptr;
            Component*                      dragging = nullptr;

            // Pointer
            std::unique_ptr<ViewInputQueue> inputs;
            std::atomic<WindowCursor>       pointer{WindowCursor::Default};
            Vec2                            cursor = Vec2::sZero();

            // Paint
            std::vector<const Component*>   roundedAncestors;
        };
    }
}
