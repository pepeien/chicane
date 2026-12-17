#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/ScrollBar/Properties.hpp"

namespace Chicane
{
    namespace Grid
    {
        class CHICANE_GRID Scrollable : public Component
        {
        public:
            Scrollable(const XmlNode& inNode);
            Scrollable(const String& inTag);
            ~Scrollable() override;

        public:
            bool onEvent(const WindowEvent& inEvent) override;
            void tick(float inDelta) override;
            Vec2 getScrollOffset() const override;
            Vec2 getScrollBarGutter() const override;

        public:
            bool isScrollPinned(const Component* inChild) const;
            bool isClippingOverflow() const;
            bool canScroll() const;
            bool canScrollX() const;
            bool canScrollY() const;
            bool hasScrollBar() const;
            bool isDragging() const;
            const Vec2& getScroll() const;
            Vec2 getScrollMax() const;
            void addScroll(const Vec2& inValue);
            void addScroll(float inX, float inY);
            void setScroll(const Vec2& inValue);
            void setScroll(float inX, float inY);
            void setVirtualContentSize(const Vec2& inValue);
            void clearVirtualContentSize();

        protected:
            bool hitScrollBar(const Vec2& inLocation) const;
            bool handleWheel(const Vec2& inDelta);
            void refreshPeripherals();
            void setPinnedPeripherals(const std::vector<Component*>& inPeripherals);
            void setPeripherals(const std::vector<Component*>& inPeripherals);
            void beginScrollBarDrag(const Vec2& inLocation);
            void updateScrollBarDrag(const Vec2& inLocation);
            void endScrollBarDrag();
            Bounds2D getScrollBarXTrack() const;
            Bounds2D getScrollBarXThumb() const;
            Bounds2D getScrollBarYTrack() const;
            Bounds2D getScrollBarYThumb() const;
            void clampScroll();
            float scrollBarThickness() const;
            float scrollBarMargin() const;
            void refreshScrollBarReservation();
            void refreshScrollBars();
            void ensureScrollBarParts(ScrollBarProperties& inBar);
            void syncScrollBarPart(
                ScrollBar* inPart, const Bounds2D& inBox, const Color::Rgba& inColor, float inDepthBias
            );

        protected:
            bool                    m_bHasVirtualContent;
            bool                    m_bShouldReserveHorizontalBar;
            bool                    m_bShouldReserveVerticalBar;
            Vec2                    m_currentPosition;
            Vec2                    m_virtualContentSize;
            ScrollBarProperties     m_horizontalBar;
            ScrollBarProperties     m_verticalBar;
            std::vector<Component*> m_pinnedPeripherals;
        };
    }
}
