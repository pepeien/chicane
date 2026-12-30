#include "Chicane/Grid/Component/Viewport.reflected.hpp"

#include <algorithm>

#include "Chicane/Grid/Component/Dock/Panel.hpp"

namespace Chicane
{
    namespace Grid
    {
        Viewport::Viewport(const XmlNode& inNode)
            : Container(inNode),
              target(String::sEmpty())
        {
            importStyleFile("Assets/Engine/UI/Components/Viewport/Index.decal");
        }

        void Viewport::onRefresh()
        {
            Container::onRefresh();

            refreshTarget();
        }

        void Viewport::onTick(float inDeltaTime)
        {
            Container::onTick(inDeltaTime);

            if (!isReference(getAttribute(TARGET_ATTRIBUTE_NAME)) && !target.isEmpty() &&
                !hasFlag(ComponentDirty::LaidOut))
            {
                return;
            }

            refreshTarget();
        }

        void Viewport::refreshSize()
        {
            if (hasParent() && m_hierarchy.parent->getTag().equals(DockPanel::TAG_ID))
            {
                const Vec2 inner = m_hierarchy.parent->getInnerLayoutSize();

                setSize(std::max(0.0f, inner.x), std::max(0.0f, inner.y));

                return;
            }

            Component::refreshSize();
        }

        void Viewport::refreshPosition()
        {
            if (hasParent() && m_hierarchy.parent->getTag().equals(DockPanel::TAG_ID))
            {
                const Style& parentStyle = m_hierarchy.parent->getStyle();

                setPosition(
                    m_hierarchy.parent->getPosition().x + parentStyle.insetLeft(),
                    m_hierarchy.parent->getPosition().y + parentStyle.insetTop()
                );
                addCursor(style.insetLeft(), style.insetTop());

                return;
            }

            Component::refreshPosition();
        }

        void Viewport::refreshTarget()
        {
            target = parseText(getAttribute(TARGET_ATTRIBUTE_NAME)).trim();

            if (target.isEmpty())
            {
                target = DEFAULT_TARGET;
            }

            style.background.image.setRaw(target);
        }
    }
}
