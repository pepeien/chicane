#include "Chicane/Grid/Component/Dock.reflected.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "Chicane/Box/Font.hpp"
#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Input/Mouse/Button/Event.hpp"
#include "Chicane/Core/Input/Mouse/Motion/Event.hpp"
#include "Chicane/Grid/Size.hpp"
#include "Chicane/Core/Window/Cursor.hpp"

#include "Chicane/Grid/Component/Button.hpp"
#include "Chicane/Grid/Component/Dock/Drop.hpp"
#include "Chicane/Grid/Component/Dock/Handle.hpp"
#include "Chicane/Grid/Style.hpp"

namespace Chicane
{
    namespace Grid
    {
        const Color::Rgba DROP_COLOR(11, 153, 125, 90);

        Dock::Dock(const XmlNode& inNode)
            : Container(inNode),
              m_regions({}),
              m_drop(new DockDrop()),
              m_resize({}),
              m_drag({})
        {
            importStyleFile("Assets/Engine/UI/Components/Dock/Index.decal");

            m_drop->setParent(this);

            refreshPeripherals();
        }

        Dock::~Dock()
        {
            delete m_drop;
            m_drop = nullptr;
        }

        bool Dock::onEvent(const WindowEvent& inEvent)
        {
            if (inEvent.type == WindowEventType::MouseButtonUp)
            {
                if (m_resize.panel)
                {
                    endResize();

                    return true;
                }

                if (m_drag.panel)
                {
                    endDrag();

                    return true;
                }

                return false;
            }

            if (inEvent.type == WindowEventType::MouseButtonDown)
            {
                Input::MouseButtonEvent event = *static_cast<Input::MouseButtonEvent*>(inEvent.data);

                if (event.button != Input::MouseButton::Left)
                {
                    return false;
                }

                DockPanel* panel = nullptr;

                if (hitResize(event.location, panel))
                {
                    beginResize(panel, event.location);

                    return true;
                }

                if (hitHandle(event.location, panel))
                {
                    beginDrag(panel, event.location);

                    return true;
                }

                return false;
            }

            if (inEvent.type == WindowEventType::MouseMotion)
            {
                Input::MouseMotionEvent event = *static_cast<Input::MouseMotionEvent*>(inEvent.data);

                if (m_resize.panel)
                {
                    updateResize(event.location);

                    return true;
                }

                if (m_drag.panel)
                {
                    updateDrag(event.location);

                    return true;
                }

                refreshResizeCursor(event.location);

                return false;
            }

            return false;
        }

        void Dock::tick(float inDeltaTime)
        {
            Component::tick(inDeltaTime);

            refreshDrop();
        }

        void Dock::refreshPeripherals()
        {
            std::vector<Component*> peripherals;

            if (m_drop)
            {
                peripherals.push_back(m_drop);
            }

            setPinnedPeripherals(peripherals);
        }

        const DockRegion* Dock::findRegion(const DockPanel* inPanel) const
        {
            if (!inPanel)
            {
                return nullptr;
            }

            const auto found = m_regions.find(inPanel);

            if (found == m_regions.end())
            {
                return nullptr;
            }

            return &found->second;
        }

        bool Dock::isHorizontal(DockSide inSide) const
        {
            return inSide == DockSide::Left || inSide == DockSide::Right;
        }

        void Dock::refreshSize()
        {
            Component::refreshSize();

            layout();

            const bool bPanel = static_cast<bool>(m_resize.panel);

            if (bPanel)
            {
                applyResizeCursor(m_resize.panel->getSide());
            }

            const bool bPanelAndActive = !bPanel && (m_drag.panel && has(m_drag.flags, DockDragFlags::Active));

            if (bPanelAndActive)
            {
                applyDragCursor();
            }
        }

        DockPanel* Dock::asPanel(Component* inComponent) const
        {
            if (!inComponent || !inComponent->getTag().equals(DockPanel::TAG_ID))
            {
                return nullptr;
            }

            return static_cast<DockPanel*>(inComponent);
        }

        void Dock::collectPanels(
            std::vector<DockPanel*>& outEdges, std::vector<DockPanel*>& outFills, std::vector<DockPanel*>& outFloats
        ) const
        {
            outEdges.clear();
            outFills.clear();
            outFloats.clear();

            for (Component* child : m_hierarchy.children)
            {
                DockPanel* panel = asPanel(child);

                if (!panel || !panel->isDisplayable())
                {
                    continue;
                }

                if (panel->isFloating())
                {
                    outFloats.push_back(panel);

                    continue;
                }

                if (panel->isFill())
                {
                    outFills.push_back(panel);

                    continue;
                }

                outEdges.push_back(panel);
            }
        }

        void Dock::sortEdges(std::vector<DockPanel*>& inOutEdges) const
        {
            auto rank = [](DockSide inSide) -> int
            {
                switch (inSide)
                {
                case DockSide::Top:
                    return 0;

                case DockSide::Bottom:
                    return 1;

                case DockSide::Left:
                    return 2;

                case DockSide::Right:
                    return 3;

                default:
                    return 4;
                }
            };

            std::stable_sort(
                inOutEdges.begin(),
                inOutEdges.end(),
                [&rank](const DockPanel* inLeft, const DockPanel* inRight)
                { return rank(inLeft->getSide()) < rank(inRight->getSide()); }
            );
        }

        void Dock::layout()
        {
            m_regions.clear();

            const Vec2 content(
                std::max(0.0f, m_layout.size.x - style.insetHorizontal()),
                std::max(0.0f, m_layout.size.y - style.insetVertical())
            );

            Bounds2D remaining;

            remaining.set(0.0f, 0.0f, content.y, content.x);

            for (Component* child : m_hierarchy.children)
            {
                if (DockPanel* panel = asPanel(child))
                {
                    panel->refreshAttributes();
                }
            }

            std::vector<DockPanel*> edges;
            std::vector<DockPanel*> fills;
            std::vector<DockPanel*> floats;

            collectPanels(edges, fills, floats);
            sortEdges(edges);

            const bool bHasFill = !fills.empty();

            for (DockPanel* panel : edges)
            {
                claim(panel, remaining, content, bHasFill);
            }

            assignFill(fills, remaining);

            for (DockPanel* panel : floats)
            {
                assignFloat(panel);
            }
        }

        void Dock::claim(DockPanel* inPanel, Bounds2D& outRemaining, const Vec2& inContent, bool bInHasFill)
        {
            const DockSide side   = inPanel->getSide();
            const float    extent = resolveExtent(inPanel, outRemaining, inContent, bInHasFill);

            DockRegion region;

            switch (side)
            {
            case DockSide::Left: {
                const float leftover = std::max(0.0f, outRemaining.right - (outRemaining.left + extent));
                const float gap      = resolveGap(side, leftover);

                region.box.set(outRemaining.top, outRemaining.left, outRemaining.bottom, outRemaining.left + extent);
                region.gap.set(outRemaining.top, region.box.right, outRemaining.bottom, region.box.right + gap);
                ((inPanel->isResizable() && gap > 0.0f) ? (region.flags |= DockRegionFlags::CanResize)
                                                        : (region.flags &= ~DockRegionFlags::CanResize));
                outRemaining.left = region.box.right + gap;

                break;
            }

            case DockSide::Right: {
                const float leftover = std::max(0.0f, (outRemaining.right - extent) - outRemaining.left);
                const float gap      = resolveGap(side, leftover);

                region.box.set(outRemaining.top, outRemaining.right - extent, outRemaining.bottom, outRemaining.right);
                region.gap.set(outRemaining.top, region.box.left - gap, outRemaining.bottom, region.box.left);
                ((inPanel->isResizable() && gap > 0.0f) ? (region.flags |= DockRegionFlags::CanResize)
                                                        : (region.flags &= ~DockRegionFlags::CanResize));
                outRemaining.right = region.box.left - gap;

                break;
            }

            case DockSide::Top: {
                const float leftover = std::max(0.0f, outRemaining.bottom - (outRemaining.top + extent));
                const float gap      = resolveGap(side, leftover);

                region.box.set(outRemaining.top, outRemaining.left, outRemaining.top + extent, outRemaining.right);
                region.gap.set(region.box.bottom, outRemaining.left, region.box.bottom + gap, outRemaining.right);
                ((inPanel->isResizable() && gap > 0.0f) ? (region.flags |= DockRegionFlags::CanResize)
                                                        : (region.flags &= ~DockRegionFlags::CanResize));
                outRemaining.top = region.box.bottom + gap;

                break;
            }

            case DockSide::Bottom: {
                const float leftover = std::max(0.0f, (outRemaining.bottom - extent) - outRemaining.top);
                const float gap      = resolveGap(side, leftover);

                region.box
                    .set(outRemaining.bottom - extent, outRemaining.left, outRemaining.bottom, outRemaining.right);

                region.gap.set(region.box.top - gap, outRemaining.left, region.box.top, outRemaining.right);
                ((inPanel->isResizable() && gap > 0.0f) ? (region.flags |= DockRegionFlags::CanResize)
                                                        : (region.flags &= ~DockRegionFlags::CanResize));
                outRemaining.bottom = region.box.top - gap;

                break;
            }

            default:
                return;
            }

            m_regions.insert_or_assign(inPanel, region);
        }

        void Dock::assignFill(const std::vector<DockPanel*>& inPanels, const Bounds2D& inRemaining)
        {
            if (inPanels.empty() || inRemaining.isEmpty())
            {
                return;
            }

            const float width         = inRemaining.right - inRemaining.left;
            const float height        = inRemaining.bottom - inRemaining.top;
            const bool  bShouldSplitX = width >= height;
            const float gap           = std::max(0.0f, bShouldSplitX ? style.gap.left.get() : style.gap.top.get());
            const float usable        = std::max(
                0.0f,
                (bShouldSplitX ? width : height) -
                    gap * static_cast<float>(inPanels.size() > 0 ? inPanels.size() - 1 : 0)
            );

            const float slice = usable / static_cast<float>(inPanels.size());

            for (std::size_t i = 0; i < inPanels.size(); i++)
            {
                DockRegion  region;
                const float offset = (slice + gap) * static_cast<float>(i);

                const bool bSplitX = static_cast<bool>(bShouldSplitX);

                if (bSplitX)
                {
                    const float left  = inRemaining.left + offset;
                    const float right = (i + 1 == inPanels.size()) ? inRemaining.right : left + slice;

                    region.box.set(inRemaining.top, left, inRemaining.bottom, right);
                }

                if (!bSplitX)
                {
                    const float top    = inRemaining.top + offset;
                    const float bottom = (i + 1 == inPanels.size()) ? inRemaining.bottom : top + slice;

                    region.box.set(top, inRemaining.left, bottom, inRemaining.right);
                }

                m_regions.insert_or_assign(inPanels.at(i), region);
            }
        }

        void Dock::assignFloat(DockPanel* inPanel)
        {
            Vec2 size = inPanel->getFloatSize();

            if (size.x <= 0.0f || size.y <= 0.0f)
            {
                size = inPanel->getSize();
            }

            if (size.x <= 0.0f)
            {
                size.x = parseExtent(DEFAULT_WIDTH_SIZE, SizeDirection::Horizontal, m_layout.size);
            }

            if (size.y <= 0.0f)
            {
                size.y = parseExtent(DEFAULT_HEIGHT_SIZE, SizeDirection::Vertical, m_layout.size);
            }

            const Vec2 position = inPanel->getFloatPosition();

            DockRegion region;

            region.box.set(position.y, position.x, position.y + size.y, position.x + size.x);
            m_regions.insert_or_assign(inPanel, region);
        }

        void Dock::refreshDrop()
        {
            if (!m_drop)
            {
                return;
            }

            m_drop->setRoot(m_hierarchy.root);
            m_drop->setParent(this);
            m_drop->setStyleFile(m_styleState.file);

            if (!m_drag.panel || !has(m_drag.flags, DockDragFlags::Active) || m_drag.drop == DockSide::Float)
            {
                m_drop->hide();

                return;
            }

            Bounds2D box = getDropPreview(m_drag.drop);
            box.left += style.insetLeft();
            box.right += style.insetLeft();
            box.top += style.insetTop();
            box.bottom += style.insetTop();
            m_drop->configure(box, DROP_COLOR);
        }

        bool Dock::hitHandle(const Vec2& inLocation, DockPanel*& outPanel) const
        {
            outPanel = nullptr;

            Component* node = getHitAt(inLocation);

            if (node && node->getTag().equals(Button::TAG_ID))
            {
                DockPanel* panel = DockPanel::sFindFrom(node);

                if (!panel || !panel->isAssignedHandle(node))
                {
                    return false;
                }
            }

            while (node && node != this)
            {
                DockPanel* panel       = DockPanel::sFindFrom(node);
                const bool bIsAssigned = panel && panel->isAssignedHandle(node);
                const bool bIsOverlay  = node->getTag().equals(DockHandle::TAG_ID);

                if (bIsAssigned || bIsOverlay)
                {
                    if (panel && panel->isGrabbable() && panel->getParent() == this && panel->isDisplayable() &&
                        (bIsAssigned || !panel->hasAssignedHandle()))
                    {
                        outPanel = panel;

                        return true;
                    }
                }

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            return false;
        }

        bool Dock::hitResize(const Vec2& inLocation, DockPanel*& outPanel) const
        {
            outPanel = nullptr;

            for (Component* child : m_hierarchy.children)
            {
                DockPanel* panel = asPanel(child);

                if (!panel)
                {
                    continue;
                }

                const DockRegion* region = findRegion(panel);

                if (!region || !has(region->flags, DockRegionFlags::CanResize))
                {
                    continue;
                }

                if (!getGapBounds(*region).contains(inLocation))
                {
                    continue;
                }

                outPanel = panel;

                return true;
            }

            return false;
        }

        Bounds2D Dock::getGapBounds(const DockRegion& inRegion) const
        {
            const Vec2 origin = getDrawPosition();

            Bounds2D result = inRegion.gap;
            result.left += origin.x + style.insetLeft();
            result.right += origin.x + style.insetLeft();
            result.top += origin.y + style.insetTop();
            result.bottom += origin.y + style.insetTop();

            return result;
        }

        Bounds2D Dock::getContentBounds() const
        {
            const Vec2 origin = getDrawPosition();

            Bounds2D result;

            result.set(
                origin.y + style.insetTop(),
                origin.x + style.insetLeft(),
                origin.y + style.insetTop() + std::max(0.0f, m_layout.size.y - style.insetVertical()),
                origin.x + style.insetLeft() + std::max(0.0f, m_layout.size.x - style.insetHorizontal())
            );

            return result;
        }

        Bounds2D Dock::getDropPreview(DockSide inSide) const
        {
            const Vec2 content(
                std::max(0.0f, m_layout.size.x - style.insetHorizontal()),
                std::max(0.0f, m_layout.size.y - style.insetVertical())
            );

            const Vec2 band(
                std::max(DROP_BAND_MIN, content.x * DROP_BAND_RATIO),
                std::max(DROP_BAND_MIN, content.y * DROP_BAND_RATIO)
            );

            Bounds2D result;

            result.set(0.0f, 0.0f, content.y, content.x);

            switch (inSide)
            {
            case DockSide::Left:
                result.right = std::min(content.x, band.x);

                break;

            case DockSide::Right:
                result.left = std::max(0.0f, content.x - band.x);

                break;

            case DockSide::Top:
                result.bottom = std::min(content.y, band.y);

                break;

            case DockSide::Bottom:
                result.top = std::max(0.0f, content.y - band.y);

                break;

            case DockSide::Fill:
                result.left += band.x * 0.5f;
                result.right -= band.x * 0.5f;
                result.top += band.y * 0.5f;
                result.bottom -= band.y * 0.5f;

                break;

            default:
                result.set(0.0f, 0.0f, 0.0f, 0.0f);

                break;
            }

            return result;
        }

        void Dock::beginResize(DockPanel* inPanel, const Vec2& inLocation)
        {
            const DockRegion* region = findRegion(inPanel);

            if (!region)
            {
                return;
            }

            const float extent = isHorizontal(inPanel->getSide()) ? (region->box.right - region->box.left)
                                                                  : (region->box.bottom - region->box.top);

            m_resize.panel       = inPanel;
            m_resize.cursor      = inLocation;
            m_resize.startExtent = extent;

            applyResizeCursor(inPanel->getSide());
        }

        void Dock::updateResize(const Vec2& inLocation)
        {
            if (!m_resize.panel)
            {
                return;
            }

            const Vec2 delta  = inLocation - m_resize.cursor;
            float      extent = m_resize.startExtent;

            switch (m_resize.panel->getSide())
            {
            case DockSide::Left:
                extent += delta.x;

                break;

            case DockSide::Right:
                extent -= delta.x;

                break;

            case DockSide::Top:
                extent += delta.y;

                break;

            case DockSide::Bottom:
                extent -= delta.y;

                break;

            default:
                return;
            }

            m_resize.panel->setExtent(extent);
        }

        void Dock::endResize()
        {
            m_resize = {};

            clearCursor();
        }

        void Dock::applyResizeCursor(DockSide inSide)
        {
            if (isHorizontal(inSide))
            {
                style.cursor.setRaw(Style::CURSOR_TYPE_EW_RESIZE);
                style.cursor.set(WindowCursor::EwResize);

                return;
            }

            style.cursor.setRaw(Style::CURSOR_TYPE_NS_RESIZE);
            style.cursor.set(WindowCursor::NsResize);
        }

        void Dock::refreshResizeCursor(const Vec2& inLocation)
        {
            DockPanel* panel = nullptr;

            if (hitResize(inLocation, panel))
            {
                applyResizeCursor(panel->getSide());

                return;
            }

            if (style.cursor.get() == WindowCursor::EwResize || style.cursor.get() == WindowCursor::NsResize)
            {
                clearCursor();
            }
        }

        void Dock::beginDrag(DockPanel* inPanel, const Vec2& inLocation)
        {
            if (!inPanel)
            {
                return;
            }

            m_drag.panel  = inPanel;
            m_drag.cursor = inLocation;
            m_drag.grab   = inLocation - inPanel->getDrawPosition();
            ((inPanel->isFloating()) ? (m_drag.flags |= DockDragFlags::Active)
                                     : (m_drag.flags &= ~DockDragFlags::Active));
            m_drag.drop = inPanel->getSide();

            if (has(m_drag.flags, DockDragFlags::Active))
            {
                applyDragCursor();
            }
        }

        void Dock::updateDrag(const Vec2& inLocation)
        {
            if (!m_drag.panel)
            {
                return;
            }

            if (!has(m_drag.flags, DockDragFlags::Active))
            {
                const float dx = inLocation.x - m_drag.cursor.x;
                const float dy = inLocation.y - m_drag.cursor.y;

                if ((dx * dx) + (dy * dy) < (DRAG_THRESHOLD * DRAG_THRESHOLD))
                {
                    return;
                }

                m_drag.flags |= DockDragFlags::Active;

                m_drag.panel->setSide(DockSide::Float);
                m_drag.panel->clearExtent();
                raise(m_drag.panel);
            }

            const Vec2 origin(getDrawPosition().x + style.insetLeft(), getDrawPosition().y + style.insetTop());
            const Vec2 content(
                std::max(0.0f, m_layout.size.x - style.insetHorizontal()),
                std::max(0.0f, m_layout.size.y - style.insetVertical())
            );

            Vec2 size = m_drag.panel->getFloatSize();

            if (size.x <= 0.0f || size.y <= 0.0f)
            {
                size = m_drag.panel->getSize();
                size.x =
                    std::clamp(size.x, HANDLE_THICKNESS * 8.0f, std::max(HANDLE_THICKNESS * 8.0f, content.x * 0.5f));
                size.y =
                    std::clamp(size.y, HANDLE_THICKNESS * 8.0f, std::max(HANDLE_THICKNESS * 8.0f, content.y * 0.5f));
                m_drag.panel->setFloatSize(size);

                m_drag.grab.x = std::clamp(m_drag.grab.x, 0.0f, size.x);
                m_drag.grab.y = std::clamp(m_drag.grab.y, 0.0f, size.y);
            }

            Vec2 position = inLocation - origin - m_drag.grab;
            position.x =
                std::clamp(position.x, HANDLE_THICKNESS - size.x, std::max(0.0f, content.x - HANDLE_THICKNESS));
            position.y =
                std::clamp(position.y, HANDLE_THICKNESS - size.y, std::max(0.0f, content.y - HANDLE_THICKNESS));

            m_drag.panel->setFloatPosition(position);

            m_drag.drop = pickDropSide(inLocation);

            applyDragCursor();
        }

        void Dock::endDrag()
        {
            if (m_drag.panel && has(m_drag.flags, DockDragFlags::Active))
            {
                const bool bDropFloat = static_cast<bool>(m_drag.drop == DockSide::Float);

                if (bDropFloat)
                {
                    m_drag.panel->setSide(DockSide::Float);
                }

                if (!bDropFloat)
                {
                    m_drag.panel->clearExtent();
                    m_drag.panel->setFloatSize(Vec2::sZero());
                    m_drag.panel->setSide(m_drag.drop);
                }

                raise(m_drag.panel);
            }

            m_drag = {};

            clearCursor();

            if (m_drop)
            {
                m_drop->hide();
            }
        }

        void Dock::applyDragCursor()
        {
            style.cursor.setRaw(Style::CURSOR_TYPE_GRABBING);
            style.cursor.set(WindowCursor::Grabbing);
        }

        void Dock::clearCursor()
        {
            style.cursor.setRaw("");
            style.cursor.set(WindowCursor::Default);
        }

        void Dock::raise(DockPanel* inPanel)
        {
            if (!inPanel)
            {
                return;
            }

            const auto found = std::find(m_hierarchy.children.begin(), m_hierarchy.children.end(), inPanel);

            if (found == m_hierarchy.children.end())
            {
                return;
            }

            m_hierarchy.children.erase(found);
            m_hierarchy.children.push_back(inPanel);
        }

        DockSide Dock::pickDropSide(const Vec2& inLocation) const
        {
            const Bounds2D content = getContentBounds();

            if (!content.contains(inLocation))
            {
                return DockSide::Float;
            }

            const Vec2 size(content.right - content.left, content.bottom - content.top);
            const Vec2 band(
                std::max(DROP_BAND_MIN, size.x * DROP_BAND_RATIO),
                std::max(DROP_BAND_MIN, size.y * DROP_BAND_RATIO)
            );

            const float left   = inLocation.x - content.left;
            const float right  = content.right - inLocation.x;
            const float top    = inLocation.y - content.top;
            const float bottom = content.bottom - inLocation.y;

            DockSide side = DockSide::Fill;
            float    best = std::numeric_limits<float>::max();

            auto consider = [&](float inDistance, float inBand, DockSide inSide)
            {
                if (inDistance > inBand || inDistance >= best)
                {
                    return;
                }

                best = inDistance;
                side = inSide;
            };

            consider(left, band.x, DockSide::Left);
            consider(right, band.x, DockSide::Right);
            consider(top, band.y, DockSide::Top);
            consider(bottom, band.y, DockSide::Bottom);

            return side;
        }

        float Dock::resolveGap(DockSide inSide, float inLeftover) const
        {
            float gap = 0.0f;

            switch (inSide)
            {
            case DockSide::Left:
                gap = style.gap.left.get();

                break;

            case DockSide::Right:
                gap = style.gap.right.get();

                break;

            case DockSide::Top:
                gap = style.gap.top.get();

                break;

            case DockSide::Bottom:
                gap = style.gap.bottom.get();

                break;

            default:
                return 0.0f;
            }

            return std::clamp(gap, 0.0f, std::max(0.0f, inLeftover));
        }

        float Dock::resolveExtent(
            DockPanel* inPanel, const Bounds2D& inRemaining, const Vec2& inContent, bool bInHasFill
        ) const
        {
            const SizeDirection direction = axisOf(inPanel->getSide());
            float               available = isHorizontal(inPanel->getSide()) ? (inRemaining.right - inRemaining.left)
                                                                             : (inRemaining.bottom - inRemaining.top);

            if (bInHasFill)
            {
                available = std::max(0.0f, available - parseExtent(DockPanel::DEFAULT_MIN_SIZE, direction, inContent));
            }

            const float minExtent = resolveLimit(
                inPanel->getMinSizeValue(),
                direction,
                inContent,
                parseExtent(DockPanel::DEFAULT_MIN_SIZE, direction, inContent)
            );

            const float maxExtent = resolveLimit(inPanel->getMaxSizeValue(), direction, inContent, available);

            float extent = available;

            const bool bHasExtent = static_cast<bool>(inPanel->hasExtent());

            if (bHasExtent)
            {
                extent = inPanel->getExtent();
            }

            if (!bHasExtent)
            {
                const String size =
                    inPanel->getSizeValue().isEmpty() ? String(DockPanel::DEFAULT_SIZE) : inPanel->getSizeValue();

                extent = parseExtent(size, direction, inContent);
            }

            return std::clamp(extent, std::min(minExtent, available), std::min(maxExtent, available));
        }

        float Dock::resolveLimit(
            const String& inValue, SizeDirection inDirection, const Vec2& inContent, float inFallback
        ) const
        {
            if (inValue.isEmpty())
            {
                return inFallback;
            }

            return parseExtent(inValue, inDirection, inContent);
        }

        float Dock::parseExtent(const String& inValue, SizeDirection inDirection, const Vec2& inContent) const
        {
            if (inValue.isEmpty())
            {
                return 0.0f;
            }

            Size parser;

            parser.setFontSize(style.font.size.get() > 0.0f ? style.font.size.get() : Box::Font::BASE_SIZE);
            parser.setParent(inContent);
            parser.setRoot(hasRoot() ? getRoot()->getSize() : inContent);
            parser.setTextParser([this](const String& inText) { return parseText(inText); });

            return std::max(0.0f, parser.parse(inValue, inDirection));
        }

        SizeDirection Dock::axisOf(DockSide inSide) const
        {
            return isHorizontal(inSide) ? SizeDirection::Horizontal : SizeDirection::Vertical;
        }
    }
}
