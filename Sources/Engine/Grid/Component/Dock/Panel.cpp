#include "Chicane/Grid/Component/Dock/Panel.reflected.hpp"

#include <algorithm>

#include "Chicane/Box/Font.hpp"

#include "Chicane/Core/Color.hpp"

#include "Chicane/Grid/Component/Dock.hpp"
#include "Chicane/Grid/Component/Dock/Handle.hpp"
#include "Chicane/Grid/Component/Dock/Region.hpp"

namespace Chicane
{
    namespace Grid
    {
        const Color::Rgba HANDLE_COLOR(0, 0, 0, 70);

        constexpr float PORTRAIT_ENTER_EM = 32.0f;
        constexpr float PORTRAIT_LEAVE_EM = 38.0f;

        DockPanel::DockPanel(const XmlNode& inNode)
            : Container(inNode),
              orientation(ORIENTATION_LANDSCAPE),
              m_panel()
        {
            m_panel.handle = new DockHandle();

            refreshAttributes();

            m_panel.handle->setParent(this);

            refreshPeripherals();
        }

        DockPanel::~DockPanel()
        {
            delete m_panel.handle;
            m_panel.handle = nullptr;
        }

        DockSide DockPanel::getSide() const
        {
            return m_panel.side;
        }

        void DockPanel::setSide(DockSide inSide)
        {
            if (m_panel.side == inSide)
            {
                return;
            }

            m_panel.side = inSide;

            setAttribute(SIDE_ATTRIBUTE_NAME, toSideString(inSide));

            if (m_hierarchy.parent)
            {
                m_hierarchy.parent->markLayoutDirty();
            }
        }

        bool DockPanel::isFill() const
        {
            return m_panel.side == DockSide::Fill;
        }

        bool DockPanel::isFloating() const
        {
            return m_panel.side == DockSide::Float;
        }

        bool DockPanel::isResizable() const
        {
            return hasFlags(DockPanelFlags::Resizable) && !isFill() && !isFloating();
        }

        bool DockPanel::isGrabbable() const
        {
            return hasFlags(DockPanelFlags::Grabbable);
        }

        DockPanelFlags DockPanel::getFlags() const
        {
            return m_panel.flags;
        }

        bool DockPanel::hasFlags(DockPanelFlags inFlag) const
        {
            return has(m_panel.flags, inFlag);
        }

        void DockPanel::setFlags(DockPanelFlags inFlag, bool bInIsEnabled)
        {
            if (bInIsEnabled)
            {
                m_panel.flags |= inFlag;

                return;
            }

            m_panel.flags &= ~inFlag;
        }

        void DockPanel::setGrabbable(bool bInIsGrabbable)
        {
            setFlags(DockPanelFlags::Grabbable, bInIsGrabbable);
            setAttribute(IS_GRABBABLE_ATTRIBUTE_NAME, bInIsGrabbable ? "true" : "false");

            refreshHandle();
        }

        const String& DockPanel::getHandleId() const
        {
            return m_panel.handleId;
        }

        Component* DockPanel::findAssignedHandle() const
        {
            if (m_panel.handleId.isEmpty())
            {
                return nullptr;
            }

            if (getId().equals(m_panel.handleId))
            {
                return const_cast<DockPanel*>(this);
            }

            for (Component* child : Component::getChildrenFlat())
            {
                if (child && child->getId().equals(m_panel.handleId))
                {
                    return child;
                }
            }

            return nullptr;
        }

        const String& DockPanel::getSizeValue() const
        {
            return m_panel.size;
        }

        const String& DockPanel::getMinSizeValue() const
        {
            return m_panel.minSize;
        }

        const String& DockPanel::getMaxSizeValue() const
        {
            return m_panel.maxSize;
        }

        bool DockPanel::hasExtent() const
        {
            return m_panel.extent >= 0.0f;
        }

        float DockPanel::getExtent() const
        {
            return m_panel.extent;
        }

        void DockPanel::setExtent(float inValue)
        {
            const float extent = std::max(0.0f, inValue);

            if (m_panel.extent == extent)
            {
                return;
            }

            m_panel.extent = extent;

            if (m_hierarchy.parent)
            {
                m_hierarchy.parent->markLayoutDirty();
            }
        }

        void DockPanel::clearExtent()
        {
            if (m_panel.extent < 0.0f)
            {
                return;
            }

            m_panel.extent = -1.0f;

            if (m_hierarchy.parent)
            {
                m_hierarchy.parent->markLayoutDirty();
            }
        }

        const Vec2& DockPanel::getFloatPosition() const
        {
            return m_panel.floatPosition;
        }

        void DockPanel::setFloatPosition(const Vec2& inValue)
        {
            if (m_panel.floatPosition.x == inValue.x && m_panel.floatPosition.y == inValue.y)
            {
                return;
            }

            m_panel.floatPosition = inValue;

            if (m_hierarchy.parent)
            {
                m_hierarchy.parent->markLayoutDirty();
            }
        }

        const Vec2& DockPanel::getFloatSize() const
        {
            return m_panel.floatSize;
        }

        void DockPanel::setFloatSize(const Vec2& inValue)
        {
            const Vec2 size(std::max(0.0f, inValue.x), std::max(0.0f, inValue.y));

            if (m_panel.floatSize.x == size.x && m_panel.floatSize.y == size.y)
            {
                return;
            }

            m_panel.floatSize = size;

            if (m_hierarchy.parent)
            {
                m_hierarchy.parent->markLayoutDirty();
            }
        }

        DockHandle* DockPanel::getHandle() const
        {
            return m_panel.handle;
        }

        bool DockPanel::hasAssignedHandle() const
        {
            return findAssignedHandle() != nullptr;
        }

        bool DockPanel::isAssignedHandle(const Component* inComponent) const
        {
            if (!inComponent || m_panel.handleId.isEmpty())
            {
                return false;
            }

            return inComponent->getId().equals(m_panel.handleId);
        }

        DockPanel* DockPanel::sFindFrom(Component* inComponent)
        {
            Component* node = inComponent;
            while (node)
            {
                if (node->getTag().equals(TAG_ID))
                {
                    return static_cast<DockPanel*>(node);
                }

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            return nullptr;
        }

        void DockPanel::refreshPeripherals()
        {
            std::vector<Component*> peripherals;

            if (m_panel.handle)
            {
                peripherals.push_back(m_panel.handle);
            }

            setPinnedPeripherals(peripherals);
        }

        void DockPanel::onRefresh()
        {
            refreshAttributes();
        }

        void DockPanel::refreshSize()
        {
            {
                const DockRegion* slot = region();

                const bool bHasSlot = static_cast<bool>(slot);

                if (bHasSlot)
                {
                    setSize(
                        std::max(0.0f, slot->box.right - slot->box.left),
                        std::max(0.0f, slot->box.bottom - slot->box.top)
                    );
                }

                if (!bHasSlot)
                {
                    Component::refreshSize();
                }
            }

            refreshOrientation();
        }

        void DockPanel::refreshPosition()
        {
            const DockRegion* slot = region();

            if (!slot || !hasParent())
            {
                Component::refreshPosition();
                refreshHandle();

                return;
            }

            const Style& parentStyle = m_hierarchy.parent->getStyle();

            setPosition(
                m_hierarchy.parent->getPosition().x + parentStyle.insetLeft() + slot->box.left,
                m_hierarchy.parent->getPosition().y + parentStyle.insetTop() + slot->box.top
            );
            addCursor(style.insetLeft(), style.insetTop());

            style.zIndex.set(isFloating() ? 100.0f : 0.0f);

            refreshHandle();
        }

        const DockRegion* DockPanel::region() const
        {
            const Dock* dock = static_cast<const Dock*>(
                hasParent() && m_hierarchy.parent->getTag().equals(Dock::TAG_ID) ? m_hierarchy.parent : nullptr
            );

            return dock ? dock->findRegion(this) : nullptr;
        }

        void DockPanel::refreshHandle()
        {
            if (!m_panel.handle)
            {
                return;
            }

            m_panel.handle->setRoot(m_hierarchy.root);
            m_panel.handle->setParent(this);
            m_panel.handle->setStyleFile(m_styleState.file);

            const Vec2& size = getSize();

            if (!isDisplayable() || !isGrabbable() || size.x <= 0.0f || size.y <= 0.0f || hasAssignedHandle())
            {
                m_panel.handle->hide();

                return;
            }

            Bounds2D box;

            box.set(0.0f, 0.0f, std::min(Dock::HANDLE_THICKNESS, size.y), size.x);
            m_panel.handle->configure(box, HANDLE_COLOR);
        }

        void DockPanel::refreshOrientation()
        {
            const Vec2 size = getSize();

            if (size.x <= 1.0f || size.y <= 1.0f)
            {
                return;
            }

            const float em      = getStyle().font.size.get() > 0.0f ? getStyle().font.size.get() : Box::Font::BASE_SIZE;
            const float widthEm = size.x / em;
            const bool  bIsPortrait =
                orientation.equals(ORIENTATION_PORTRAIT) ? widthEm < PORTRAIT_LEAVE_EM : widthEm < PORTRAIT_ENTER_EM;

            const String next = bIsPortrait ? ORIENTATION_PORTRAIT : ORIENTATION_LANDSCAPE;

            if (orientation.equals(next))
            {
                return;
            }

            orientation = next;
        }

        void DockPanel::refreshAttributes()
        {
            m_panel.side     = parseSide(parseText(getAttribute(SIDE_ATTRIBUTE_NAME)).trim());
            m_panel.size     = parseText(getAttribute(SIZE_ATTRIBUTE_NAME)).trim();
            m_panel.minSize  = parseText(getAttribute(MIN_SIZE_ATTRIBUTE_NAME)).trim();
            m_panel.maxSize  = parseText(getAttribute(MAX_SIZE_ATTRIBUTE_NAME)).trim();
            m_panel.handleId = parseText(getAttribute(HANDLE_ATTRIBUTE_NAME)).trim();
            ((parseFlag(getAttribute(IS_RESIZABLE_ATTRIBUTE_NAME), !isFill() && !isFloating()))
                 ? (m_panel.flags |= DockPanelFlags::Resizable)
                 : (m_panel.flags &= ~DockPanelFlags::Resizable));
            ((parseFlag(getAttribute(IS_GRABBABLE_ATTRIBUTE_NAME), true))
                 ? (m_panel.flags |= DockPanelFlags::Grabbable)
                 : (m_panel.flags &= ~DockPanelFlags::Grabbable));
        }

        DockSide DockPanel::parseSide(const String& inValue) const
        {
            const String value = inValue.toLower();

            if (value.equals(SIDE_TYPE_LEFT))
            {
                return DockSide::Left;
            }

            if (value.equals(SIDE_TYPE_RIGHT))
            {
                return DockSide::Right;
            }

            if (value.equals(SIDE_TYPE_TOP))
            {
                return DockSide::Top;
            }

            if (value.equals(SIDE_TYPE_BOTTOM))
            {
                return DockSide::Bottom;
            }

            if (value.equals(SIDE_TYPE_FLOAT))
            {
                return DockSide::Float;
            }

            return DockSide::Fill;
        }

        String DockPanel::toSideString(DockSide inSide) const
        {
            switch (inSide)
            {
            case DockSide::Left:
                return SIDE_TYPE_LEFT;

            case DockSide::Right:
                return SIDE_TYPE_RIGHT;

            case DockSide::Top:
                return SIDE_TYPE_TOP;

            case DockSide::Bottom:
                return SIDE_TYPE_BOTTOM;

            case DockSide::Float:
                return SIDE_TYPE_FLOAT;

            default:
                return SIDE_TYPE_FILL;
            }
        }

        bool DockPanel::parseFlag(const String& inValue, bool bInFallback) const
        {
            const String value = parseText(inValue).trim().toLower();

            if (value.isEmpty())
            {
                return bInFallback;
            }

            if (value.equals("true", "1", "yes"))
            {
                return true;
            }

            if (value.equals("false", "0", "no"))
            {
                return false;
            }

            return bInFallback;
        }
    }
}
