#include "Chicane/Grid/Component/Scrollable.hpp"

#include <algorithm>
#include <cmath>

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Input/Mouse/Button/Event.hpp"
#include "Chicane/Core/Input/Mouse/Motion/Event.hpp"
#include "Chicane/Core/Input/Mouse/Wheel/Event.hpp"
#include "Chicane/Grid/Style/Overflow.hpp"

namespace Chicane
{
    namespace Grid
    {
        const Color::Rgba SCROLL_BAR_TRACK_COLOR(0, 0, 0, 110);
        const Color::Rgba SCROLL_BAR_THUMB_COLOR(210, 210, 210, 210);
        constexpr float   SCROLL_BAR_MARGIN_EM = 0.25f;

        Scrollable::Scrollable(const XmlNode& inNode)
            : Component(inNode),
              m_currentPosition(Vec2::sZero()),
              m_virtualContentSize(Vec2::sZero()),
              m_flags(ScrollableFlags::None),
              m_horizontalBar({}),
              m_verticalBar({}),
              m_pinnedPeripherals({})
        {}

        Scrollable::Scrollable(const String& inTag)
            : Component(inTag),
              m_currentPosition(Vec2::sZero()),
              m_virtualContentSize(Vec2::sZero()),
              m_flags(ScrollableFlags::None),
              m_horizontalBar({}),
              m_verticalBar({}),
              m_pinnedPeripherals({})
        {}

        Scrollable::~Scrollable()
        {
            m_horizontalBar.destroy();
            m_verticalBar.destroy();
        }

        void Scrollable::tick(float inDelta)
        {
            refreshScrollBarReservation();

            const Vec2 previous = m_currentPosition;

            Component::tick(inDelta);
            refreshScrollBarReservation();

            const bool bOverflowChanged = has(m_horizontalBar.flags, ScrollBarFlags::Visible) != canScrollX() ||
                                          has(m_verticalBar.flags, ScrollBarFlags::Visible) != canScrollY();

            if (!hasFlag(ComponentDirty::LaidOut) && !bOverflowChanged && previous.x == m_currentPosition.x &&
                previous.y == m_currentPosition.y)
            {
                return;
            }

            const Vec2 beforeClamp = m_currentPosition;

            clampScroll();

            if (m_currentPosition.x != beforeClamp.x || m_currentPosition.y != beforeClamp.y)
            {
                markPaintDirtySubtree();
            }

            refreshScrollBars();
        }

        bool Scrollable::onEvent(const WindowEvent& inEvent)
        {
            if (inEvent.type == WindowEventType::MouseButtonUp)
            {
                if (!isDragging())
                {
                    return false;
                }

                endScrollBarDrag();

                return true;
            }

            if (inEvent.type == WindowEventType::MouseButtonDown)
            {
                Input::MouseButtonEvent event = *static_cast<Input::MouseButtonEvent*>(inEvent.data);

                if (event.button != Input::MouseButton::Left || !hitScrollBar(event.location))
                {
                    return false;
                }

                beginScrollBarDrag(event.location);

                return true;
            }

            if (inEvent.type == WindowEventType::MouseMotion)
            {
                if (!isDragging())
                {
                    return false;
                }

                Input::MouseMotionEvent event = *static_cast<Input::MouseMotionEvent*>(inEvent.data);

                updateScrollBarDrag(event.location);

                return true;
            }

            if (inEvent.type == WindowEventType::MouseWheel)
            {
                Input::MouseWheelEvent event = *static_cast<Input::MouseWheelEvent*>(inEvent.data);

                if (!canScroll() || !containsPoint(event.location))
                {
                    return false;
                }

                return handleWheel(event.delta);
            }

            return false;
        }

        bool Scrollable::handleWheel(const Vec2& inDelta)
        {
            const float step = std::max(16.0f, style.font.size.get() * 3.0f);

            Vec2 delta = Vec2::sZero();

            if (canScrollX())
            {
                delta.x = -inDelta.x * step;
            }

            if (canScrollY())
            {
                delta.y = -inDelta.y * step;
            }

            if (!canScrollY() && canScrollX() && std::fabs(inDelta.y) > std::fabs(inDelta.x))
            {
                delta.x = -inDelta.y * step;
            }

            addScroll(delta);

            return true;
        }

        bool Scrollable::isScrollPinned(const Component* inChild) const
        {
            if (!inChild)
            {
                return false;
            }

            return std::find(m_pinnedPeripherals.begin(), m_pinnedPeripherals.end(), inChild) !=
                   m_pinnedPeripherals.end();
        }

        void Scrollable::setPinnedPeripherals(const std::vector<Component*>& inPeripherals)
        {
            m_pinnedPeripherals = inPeripherals;

            Component::setPeripherals(inPeripherals);
        }

        void Scrollable::setPeripherals(const std::vector<Component*>& inPeripherals)
        {
            m_pinnedPeripherals.clear();
            Component::setPeripherals(inPeripherals);
        }

        void Scrollable::refreshPeripherals()
        {
            std::vector<Component*> peripherals;

            m_verticalBar.append(peripherals);
            m_horizontalBar.append(peripherals);

            setPinnedPeripherals(peripherals);
        }

        const Vec2& Scrollable::getScroll() const
        {
            return m_currentPosition;
        }

        Vec2 Scrollable::getScrollOffset() const
        {
            return m_currentPosition;
        }

        Vec2 Scrollable::getScrollBarGutter() const
        {
            const float slot = scrollBarThickness() + scrollBarMargin();

            return Vec2(
                has(m_flags, ScrollableFlags::ReserveVerticalBar) ? slot : 0.0f,
                has(m_flags, ScrollableFlags::ReserveHorizontalBar) ? slot : 0.0f
            );
        }

        Vec2 Scrollable::getScrollMax() const
        {
            const Vec2 content =
                has(m_flags, ScrollableFlags::HasVirtualContent) ? m_virtualContentSize : getChildrenContentSize();

            const Vec2      inner    = getInnerLayoutSize();
            const float     innerW   = std::max(0.0f, inner.x);
            const float     innerH   = std::max(0.0f, inner.y);
            constexpr float kEpsilon = 1.0f;

            return Vec2(std::max(0.0f, content.x - innerW - kEpsilon), std::max(0.0f, content.y - innerH - kEpsilon));
        }

        void Scrollable::setVirtualContentSize(const Vec2& inValue)
        {
            if (has(m_flags, ScrollableFlags::HasVirtualContent) && m_virtualContentSize.x == inValue.x &&
                m_virtualContentSize.y == inValue.y)
            {
                return;
            }

            m_virtualContentSize = inValue;
            m_flags |= ScrollableFlags::HasVirtualContent;

            refreshScrollBarReservation();
            refreshScrollBars();
        }

        void Scrollable::clearVirtualContentSize()
        {
            if (!has(m_flags, ScrollableFlags::HasVirtualContent))
            {
                return;
            }

            m_virtualContentSize = Vec2::sZero();
            m_flags &= ~ScrollableFlags::HasVirtualContent;

            refreshScrollBarReservation();
            refreshScrollBars();
        }

        void Scrollable::addScroll(const Vec2& inValue)
        {
            addScroll(inValue.x, inValue.y);
        }

        void Scrollable::addScroll(float inX, float inY)
        {
            setScroll(m_currentPosition.x + inX, m_currentPosition.y + inY);
        }

        void Scrollable::setScroll(const Vec2& inValue)
        {
            setScroll(inValue.x, inValue.y);
        }

        void Scrollable::setScroll(float inX, float inY)
        {
            const Vec2 previous = m_currentPosition;

            m_currentPosition.x = inX;
            m_currentPosition.y = inY;

            clampScroll();

            if (m_currentPosition.x == previous.x && m_currentPosition.y == previous.y)
            {
                return;
            }

            markPaintDirtySubtree();
            refreshScrollBars();
        }

        bool Scrollable::isClippingOverflow() const
        {
            return style.isClippingOverflow();
        }

        bool Scrollable::canScroll() const
        {
            return canScrollX() || canScrollY();
        }

        bool Scrollable::canScrollX() const
        {
            const StyleOverflow overflow = style.overflowX.get();

            if (overflow == StyleOverflow::Scroll)
            {
                return true;
            }

            if (overflow == StyleOverflow::Auto)
            {
                return getScrollMax().x > 0.0f;
            }

            return false;
        }

        bool Scrollable::canScrollY() const
        {
            const StyleOverflow overflow = style.overflowY.get();

            if (overflow == StyleOverflow::Scroll)
            {
                return true;
            }

            if (overflow == StyleOverflow::Auto)
            {
                return getScrollMax().y > 0.0f;
            }

            return false;
        }

        bool Scrollable::hasScrollBar() const
        {
            return has(m_horizontalBar.flags, ScrollBarFlags::Visible) ||
                   has(m_verticalBar.flags, ScrollBarFlags::Visible);
        }

        bool Scrollable::isDragging() const
        {
            return has(m_horizontalBar.flags, ScrollBarFlags::Dragging) ||
                   has(m_verticalBar.flags, ScrollBarFlags::Dragging);
        }

        bool Scrollable::hitScrollBar(const Vec2& inLocation) const
        {
            if (has(m_verticalBar.flags, ScrollBarFlags::Visible) && getScrollBarYTrack().contains(inLocation))
            {
                return true;
            }

            if (has(m_horizontalBar.flags, ScrollBarFlags::Visible) && getScrollBarXTrack().contains(inLocation))
            {
                return true;
            }

            return false;
        }

        void Scrollable::beginScrollBarDrag(const Vec2& inLocation)
        {
            if (has(m_verticalBar.flags, ScrollBarFlags::Visible) && getScrollBarYTrack().contains(inLocation))
            {
                const Bounds2D thumb     = getScrollBarYThumb();
                const Bounds2D track     = getScrollBarYTrack();
                const float    thumbSize = thumb.bottom - thumb.top;

                if (!thumb.contains(inLocation))
                {
                    const float travel = (track.bottom - track.top) - thumbSize;

                    if (travel > 0.0f && getScrollMax().y > 0.0f)
                    {
                        const float ratio =
                            std::clamp((inLocation.y - track.top - thumbSize * 0.5f) / travel, 0.0f, 1.0f);
                        setScroll(m_currentPosition.x, ratio * getScrollMax().y);
                    }
                }

                m_verticalBar.grab = inLocation.y - getScrollBarYThumb().top;
                m_verticalBar.flags |= ScrollBarFlags::Dragging;
                m_horizontalBar.flags &= ~ScrollBarFlags::Dragging;

                return;
            }

            if (has(m_horizontalBar.flags, ScrollBarFlags::Visible) && getScrollBarXTrack().contains(inLocation))
            {
                const Bounds2D thumb     = getScrollBarXThumb();
                const Bounds2D track     = getScrollBarXTrack();
                const float    thumbSize = thumb.right - thumb.left;

                if (!thumb.contains(inLocation))
                {
                    const float travel = (track.right - track.left) - thumbSize;

                    if (travel > 0.0f && getScrollMax().x > 0.0f)
                    {
                        const float ratio =
                            std::clamp((inLocation.x - track.left - thumbSize * 0.5f) / travel, 0.0f, 1.0f);
                        setScroll(ratio * getScrollMax().x, m_currentPosition.y);
                    }
                }

                m_horizontalBar.grab = inLocation.x - getScrollBarXThumb().left;
                m_horizontalBar.flags |= ScrollBarFlags::Dragging;
                m_verticalBar.flags &= ~ScrollBarFlags::Dragging;
            }
        }

        void Scrollable::updateScrollBarDrag(const Vec2& inLocation)
        {
            if (has(m_verticalBar.flags, ScrollBarFlags::Dragging) && has(m_verticalBar.flags, ScrollBarFlags::Visible))
            {
                const Bounds2D track     = getScrollBarYTrack();
                const float    thumbSize = m_verticalBar.thumb.bottom - m_verticalBar.thumb.top;
                const float    travel    = (track.bottom - track.top) - thumbSize;

                if (travel > 0.0f && getScrollMax().y > 0.0f)
                {
                    const float ratio =
                        std::clamp((inLocation.y - track.top - m_verticalBar.grab) / travel, 0.0f, 1.0f);
                    setScroll(m_currentPosition.x, ratio * getScrollMax().y);
                }
            }

            if (has(m_horizontalBar.flags, ScrollBarFlags::Dragging) &&
                has(m_horizontalBar.flags, ScrollBarFlags::Visible))
            {
                const Bounds2D track     = getScrollBarXTrack();
                const float    thumbSize = m_horizontalBar.thumb.right - m_horizontalBar.thumb.left;
                const float    travel    = (track.right - track.left) - thumbSize;

                if (travel > 0.0f && getScrollMax().x > 0.0f)
                {
                    const float ratio =
                        std::clamp((inLocation.x - track.left - m_horizontalBar.grab) / travel, 0.0f, 1.0f);
                    setScroll(ratio * getScrollMax().x, m_currentPosition.y);
                }
            }
        }

        void Scrollable::endScrollBarDrag()
        {
            m_horizontalBar.flags &= ~ScrollBarFlags::Dragging;
            m_verticalBar.flags &= ~ScrollBarFlags::Dragging;
        }

        Bounds2D Scrollable::getScrollBarXTrack() const
        {
            const Vec2 origin = getDrawPosition();

            Bounds2D result = m_horizontalBar.track;
            result.left += origin.x;
            result.right += origin.x;
            result.top += origin.y;
            result.bottom += origin.y;

            return result;
        }

        Bounds2D Scrollable::getScrollBarXThumb() const
        {
            const Vec2 origin = getDrawPosition();

            Bounds2D result = m_horizontalBar.thumb;
            result.left += origin.x;
            result.right += origin.x;
            result.top += origin.y;
            result.bottom += origin.y;

            return result;
        }

        Bounds2D Scrollable::getScrollBarYTrack() const
        {
            const Vec2 origin = getDrawPosition();

            Bounds2D result = m_verticalBar.track;
            result.left += origin.x;
            result.right += origin.x;
            result.top += origin.y;
            result.bottom += origin.y;

            return result;
        }

        Bounds2D Scrollable::getScrollBarYThumb() const
        {
            const Vec2 origin = getDrawPosition();

            Bounds2D result = m_verticalBar.thumb;
            result.left += origin.x;
            result.right += origin.x;
            result.top += origin.y;
            result.bottom += origin.y;

            return result;
        }

        float Scrollable::scrollBarThickness() const
        {
            return std::max(6.0f, style.font.size.get() * 0.45f);
        }

        float Scrollable::scrollBarMargin() const
        {
            return std::max(0.0f, style.font.size.get() * SCROLL_BAR_MARGIN_EM);
        }

        void Scrollable::refreshScrollBarReservation()
        {
            const StyleOverflow overflowX   = style.overflowX.get();
            const StyleOverflow overflowY   = style.overflowY.get();
            const bool          canReserveX = overflowX == StyleOverflow::Scroll || overflowX == StyleOverflow::Auto;
            const bool          canReserveY = overflowY == StyleOverflow::Scroll || overflowY == StyleOverflow::Auto;

            if (!canReserveX && !canReserveY)
            {
                if (!has(m_flags, ScrollableFlags::ReserveHorizontalBar) &&
                    !has(m_flags, ScrollableFlags::ReserveVerticalBar))
                {
                    return;
                }

                m_flags &= ~ScrollableFlags::ReserveHorizontalBar;
                m_flags &= ~ScrollableFlags::ReserveVerticalBar;

                markLayoutDirty();

                return;
            }

            const Vec2 paddingBox = Component::getContentSize();
            const Vec2 content =
                has(m_flags, ScrollableFlags::HasVirtualContent) ? m_virtualContentSize : getChildrenContentSize();

            constexpr float kEpsilon = 1.0f;

            auto needsBar = [kEpsilon](StyleOverflow overflow, float contentSize, float innerSize) -> bool
            {
                if (overflow == StyleOverflow::Scroll)
                {
                    return true;
                }

                if (overflow == StyleOverflow::Auto)
                {
                    return contentSize > innerSize + kEpsilon;
                }

                return false;
            };

            const bool bShouldReserveY = canReserveY && needsBar(overflowY, content.y, paddingBox.y);
            const bool bShouldReserveX = canReserveX && needsBar(overflowX, content.x, paddingBox.x);

            if (bShouldReserveY == has(m_flags, ScrollableFlags::ReserveVerticalBar) &&
                bShouldReserveX == has(m_flags, ScrollableFlags::ReserveHorizontalBar))
            {
                return;
            }

            ((bShouldReserveY) ? (m_flags |= ScrollableFlags::ReserveVerticalBar)
                               : (m_flags &= ~ScrollableFlags::ReserveVerticalBar));
            ((bShouldReserveX) ? (m_flags |= ScrollableFlags::ReserveHorizontalBar)
                               : (m_flags &= ~ScrollableFlags::ReserveHorizontalBar));

            markLayoutDirty();
        }

        void Scrollable::clampScroll()
        {
            const Vec2 maxScroll = getScrollMax();

            const bool bCanScrollX = static_cast<bool>(canScrollX());

            if (bCanScrollX)
            {
                m_currentPosition.x = std::clamp(m_currentPosition.x, 0.0f, maxScroll.x);
            }

            if (!bCanScrollX)
            {
                m_currentPosition.x = 0.0f;
            }

            const bool bCanScrollY = static_cast<bool>(canScrollY());

            if (bCanScrollY)
            {
                m_currentPosition.y = std::clamp(m_currentPosition.y, 0.0f, maxScroll.y);
            }

            if (!bCanScrollY)
            {
                m_currentPosition.y = 0.0f;
            }
        }

        void Scrollable::refreshScrollBars()
        {
            ((canScrollX()) ? (m_horizontalBar.flags |= ScrollBarFlags::Visible)
                            : (m_horizontalBar.flags &= ~ScrollBarFlags::Visible));
            ((canScrollY()) ? (m_verticalBar.flags |= ScrollBarFlags::Visible)
                            : (m_verticalBar.flags &= ~ScrollBarFlags::Visible));

            const float thickness = scrollBarThickness();
            const float minThumb  = std::max(thickness * 2.0f, 16.0f);
            const Vec2  maxScroll = getScrollMax();
            const float padLeft   = style.insetLeft();
            const float padRight  = style.insetRight();
            const float padTop    = style.insetTop();
            const float padBottom = style.insetBottom();
            const float innerW    = std::max(0.0f, m_layout.size.x - padLeft - padRight);
            const float innerH    = std::max(0.0f, m_layout.size.y - padTop - padBottom);

            if (has(m_verticalBar.flags, ScrollBarFlags::Visible))
            {
                const float trackSize =
                    std::max(0.0f, innerH - (has(m_horizontalBar.flags, ScrollBarFlags::Visible) ? thickness : 0.0f));

                const float content   = trackSize + maxScroll.y;
                const float thumbHi   = trackSize;
                const float thumbLo   = std::min(minThumb, thumbHi);
                const float thumbSize = std::clamp(trackSize * (trackSize / std::max(content, 1.0f)), thumbLo, thumbHi);
                const float travel    = std::max(0.0f, trackSize - thumbSize);
                const float ratio     = maxScroll.y > 0.0f ? (m_currentPosition.y / maxScroll.y) : 0.0f;

                m_verticalBar.track.left   = std::max(padLeft, padLeft + innerW - thickness);
                m_verticalBar.track.right  = padLeft + innerW;
                m_verticalBar.track.top    = padTop;
                m_verticalBar.track.bottom = padTop + trackSize;

                m_verticalBar.thumb.left   = m_verticalBar.track.left;
                m_verticalBar.thumb.right  = m_verticalBar.track.right;
                m_verticalBar.thumb.top    = padTop + travel * ratio;
                m_verticalBar.thumb.bottom = m_verticalBar.thumb.top + thumbSize;
            }

            if (has(m_horizontalBar.flags, ScrollBarFlags::Visible))
            {
                const float trackSize =
                    std::max(0.0f, innerW - (has(m_verticalBar.flags, ScrollBarFlags::Visible) ? thickness : 0.0f));

                const float content   = trackSize + maxScroll.x;
                const float thumbHi   = trackSize;
                const float thumbLo   = std::min(minThumb, thumbHi);
                const float thumbSize = std::clamp(trackSize * (trackSize / std::max(content, 1.0f)), thumbLo, thumbHi);
                const float travel    = std::max(0.0f, trackSize - thumbSize);
                const float ratio     = maxScroll.x > 0.0f ? (m_currentPosition.x / maxScroll.x) : 0.0f;

                m_horizontalBar.track.left   = padLeft;
                m_horizontalBar.track.right  = padLeft + trackSize;
                m_horizontalBar.track.top    = std::max(padTop, padTop + innerH - thickness);
                m_horizontalBar.track.bottom = padTop + innerH;

                m_horizontalBar.thumb.top    = m_horizontalBar.track.top;
                m_horizontalBar.thumb.bottom = m_horizontalBar.track.bottom;
                m_horizontalBar.thumb.left   = padLeft + travel * ratio;
                m_horizontalBar.thumb.right  = m_horizontalBar.thumb.left + thumbSize;
            }

            if (has(m_verticalBar.flags, ScrollBarFlags::Visible))
            {
                ensureScrollBarParts(m_verticalBar);
            }

            if (has(m_horizontalBar.flags, ScrollBarFlags::Visible))
            {
                ensureScrollBarParts(m_horizontalBar);
            }

            const bool bVisible2 = static_cast<bool>(has(m_verticalBar.flags, ScrollBarFlags::Visible));

            if (bVisible2)
            {
                syncScrollBarPart(m_verticalBar.trackBar, m_verticalBar.track, SCROLL_BAR_TRACK_COLOR, 0.0f);
                syncScrollBarPart(m_verticalBar.thumbBar, m_verticalBar.thumb, SCROLL_BAR_THUMB_COLOR, 0.1f);
            }

            const bool bTrackBar2 = !bVisible2 && (m_verticalBar.trackBar);

            if (bTrackBar2)
            {
                m_verticalBar.trackBar->hide();
                m_verticalBar.thumbBar->hide();
            }

            const bool bIsVisible = static_cast<bool>(has(m_horizontalBar.flags, ScrollBarFlags::Visible));

            if (bIsVisible)
            {
                syncScrollBarPart(m_horizontalBar.trackBar, m_horizontalBar.track, SCROLL_BAR_TRACK_COLOR, 0.0f);
                syncScrollBarPart(m_horizontalBar.thumbBar, m_horizontalBar.thumb, SCROLL_BAR_THUMB_COLOR, 0.1f);
            }

            const bool bTrackBar = !bIsVisible && (m_horizontalBar.trackBar);

            if (bTrackBar)
            {
                m_horizontalBar.trackBar->hide();
                m_horizontalBar.thumbBar->hide();
            }
        }

        void Scrollable::ensureScrollBarParts(ScrollBarProperties& inBar)
        {
            auto makePart = [this]() -> ScrollBar*
            {
                ScrollBar* part = new ScrollBar();

                part->setRoot(m_hierarchy.root);
                part->setParent(this);
                part->setStyleFile(m_styleState.file);

                return part;
            };

            if (!inBar.trackBar)
            {
                inBar.trackBar = makePart();

                refreshPeripherals();
            }

            if (!inBar.thumbBar)
            {
                inBar.thumbBar = makePart();

                refreshPeripherals();
            }
        }

        void Scrollable::syncScrollBarPart(
            ScrollBar* inPart, const Bounds2D& inBox, const Color::Rgba& inColor, float inDepthBias
        )
        {
            if (!inPart)
            {
                return;
            }

            inPart->configure(inBox, inColor, inDepthBias);
        }
    }
}
