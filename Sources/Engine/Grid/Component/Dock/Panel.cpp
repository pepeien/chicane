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
              m_side(DockSide::Fill),
              m_size(String::sEmpty()),
              m_minSize(String::sEmpty()),
              m_maxSize(String::sEmpty()),
              m_handleId(String::sEmpty()),
              m_bIsResizable(true),
              m_bIsGrabbable(true),
              m_extent(-1.0f),
              m_floatPosition(Vec2::sZero()),
              m_floatSize(Vec2::sZero()),
              m_handle(new DockHandle())
        {
            refreshAttributes();

            m_handle->setParent(this);

            refreshPeripherals();
        }

        DockPanel::~DockPanel()
        {
            delete m_handle;
            m_handle = nullptr;
        }

        DockSide DockPanel::getSide() const
        {
            return m_side;
        }

        void DockPanel::setSide(DockSide inSide)
        {
            if (m_side == inSide)
            {
                return;
            }

            m_side = inSide;
            setAttribute(SIDE_ATTRIBUTE_NAME, toSideString(inSide));

            if (m_parent)
            {
                m_parent->markLayoutDirty();
            }
        }

        bool DockPanel::isFill() const
        {
            return m_side == DockSide::Fill;
        }

        bool DockPanel::isFloating() const
        {
            return m_side == DockSide::Float;
        }

        bool DockPanel::isResizable() const
        {
            return m_bIsResizable && !isFill() && !isFloating();
        }

        bool DockPanel::isGrabbable() const
        {
            return m_bIsGrabbable;
        }

        void DockPanel::setGrabbable(bool bInIsGrabbable)
        {
            m_bIsGrabbable = bInIsGrabbable;
            setAttribute(IS_GRABBABLE_ATTRIBUTE_NAME, bInIsGrabbable ? "true" : "false");

            refreshHandle();
        }

        const String& DockPanel::getHandleId() const
        {
            return m_handleId;
        }

        Component* DockPanel::findAssignedHandle() const
        {
            if (m_handleId.isEmpty())
            {
                return nullptr;
            }

            if (getId().equals(m_handleId))
            {
                return const_cast<DockPanel*>(this);
            }

            for (Component* child : Component::getChildrenFlat())
            {
                if (child && child->getId().equals(m_handleId))
                {
                    return child;
                }
            }

            return nullptr;
        }

        const String& DockPanel::getSizeValue() const
        {
            return m_size;
        }

        const String& DockPanel::getMinSizeValue() const
        {
            return m_minSize;
        }

        const String& DockPanel::getMaxSizeValue() const
        {
            return m_maxSize;
        }

        bool DockPanel::hasExtent() const
        {
            return m_extent >= 0.0f;
        }

        float DockPanel::getExtent() const
        {
            return m_extent;
        }

        void DockPanel::setExtent(float inValue)
        {
            const float extent = std::max(0.0f, inValue);
            if (m_extent == extent)
            {
                return;
            }

            m_extent = extent;

            if (m_parent)
            {
                m_parent->markLayoutDirty();
            }
        }

        void DockPanel::clearExtent()
        {
            if (m_extent < 0.0f)
            {
                return;
            }

            m_extent = -1.0f;

            if (m_parent)
            {
                m_parent->markLayoutDirty();
            }
        }

        const Vec2& DockPanel::getFloatPosition() const
        {
            return m_floatPosition;
        }

        void DockPanel::setFloatPosition(const Vec2& inValue)
        {
            if (m_floatPosition.x == inValue.x && m_floatPosition.y == inValue.y)
            {
                return;
            }

            m_floatPosition = inValue;

            if (m_parent)
            {
                m_parent->markLayoutDirty();
            }
        }

        const Vec2& DockPanel::getFloatSize() const
        {
            return m_floatSize;
        }

        void DockPanel::setFloatSize(const Vec2& inValue)
        {
            const Vec2 size(std::max(0.0f, inValue.x), std::max(0.0f, inValue.y));
            if (m_floatSize.x == size.x && m_floatSize.y == size.y)
            {
                return;
            }

            m_floatSize = size;

            if (m_parent)
            {
                m_parent->markLayoutDirty();
            }
        }

        DockHandle* DockPanel::getHandle() const
        {
            return m_handle;
        }

        bool DockPanel::hasAssignedHandle() const
        {
            return findAssignedHandle() != nullptr;
        }

        bool DockPanel::isAssignedHandle(const Component* inComponent) const
        {
            if (!inComponent || m_handleId.isEmpty())
            {
                return false;
            }

            return inComponent->getId().equals(m_handleId);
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

            if (m_handle)
            {
                peripherals.push_back(m_handle);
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

            const Style& parentStyle = m_parent->getStyle();
            setPosition(
                m_parent->getPosition().x + parentStyle.insetLeft() + slot->box.left,
                m_parent->getPosition().y + parentStyle.insetTop() + slot->box.top
            );
            addCursor(style.insetLeft(), style.insetTop());

            style.zIndex.set(isFloating() ? 100.0f : 0.0f);

            refreshHandle();
        }

        const DockRegion* DockPanel::region() const
        {
            const Dock* dock =
                static_cast<const Dock*>(hasParent() && m_parent->getTag().equals(Dock::TAG_ID) ? m_parent : nullptr);

            return dock ? dock->findRegion(this) : nullptr;
        }

        void DockPanel::refreshHandle()
        {
            if (!m_handle)
            {
                return;
            }

            m_handle->setRoot(m_root);
            m_handle->setParent(this);
            m_handle->setStyleFile(m_styleFile);

            const Vec2& size = getSize();
            if (!isDisplayable() || !isGrabbable() || size.x <= 0.0f || size.y <= 0.0f || hasAssignedHandle())
            {
                m_handle->hide();

                return;
            }

            Bounds2D box;
            box.set(0.0f, 0.0f, std::min(Dock::HANDLE_THICKNESS, size.y), size.x);
            m_handle->configure(box, HANDLE_COLOR);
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
            m_side         = parseSide(parseText(getAttribute(SIDE_ATTRIBUTE_NAME)).trim());
            m_size         = parseText(getAttribute(SIZE_ATTRIBUTE_NAME)).trim();
            m_minSize      = parseText(getAttribute(MIN_SIZE_ATTRIBUTE_NAME)).trim();
            m_maxSize      = parseText(getAttribute(MAX_SIZE_ATTRIBUTE_NAME)).trim();
            m_handleId     = parseText(getAttribute(HANDLE_ATTRIBUTE_NAME)).trim();
            m_bIsResizable = parseFlag(getAttribute(IS_RESIZABLE_ATTRIBUTE_NAME), !isFill() && !isFloating());
            m_bIsGrabbable = parseFlag(getAttribute(IS_GRABBABLE_ATTRIBUTE_NAME), true);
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
