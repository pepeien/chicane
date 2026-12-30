#include "Chicane/Grid/Component/Dock/Handle.reflected.hpp"

#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/Window/Cursor.hpp"

#include "Chicane/Grid/Style.hpp"

namespace Chicane
{
    namespace Grid
    {
        DockHandle::DockHandle()
            : Component(TAG_ID),
              m_depthBias(0.0f)
        {
            Primitive primitive = {};
            primitive.indices   = {0, 1, 2, 2, 3, 0};

            Vertex vertex     = {};
            vertex.uv.x       = 0.0f;
            vertex.uv.y       = 0.0f;
            vertex.position.x = -0.5f;
            vertex.position.y = -0.5f;
            primitive.vertices.push_back(vertex);

            vertex.uv.x       = 1.0f;
            vertex.position.x = 0.5f;
            primitive.vertices.push_back(vertex);

            vertex.uv.y       = 1.0f;
            vertex.position.y = 0.5f;
            primitive.vertices.push_back(vertex);

            vertex.uv.x       = 0.0f;
            vertex.position.x = -0.5f;
            primitive.vertices.push_back(vertex);

            setPrimitive(primitive);
        }

        bool DockHandle::isDrawable() const
        {
            if (!hasParent() || !m_hierarchy.parent->isDisplayable())
            {
                return false;
            }

            return isVisible() && isSolid() && hasPrimitive();
        }

        float DockHandle::getDepth() const
        {
            if (!hasParent())
            {
                return 50.0f + m_depthBias;
            }

            return m_hierarchy.parent->getDepth() + 50.0f + m_depthBias;
        }

        void DockHandle::configure(const Bounds2D& inBox, const Color::Rgba& inColor)
        {
            if (inBox.isEmpty())
            {
                hide();

                return;
            }

            m_depthBias = 0.0f;

            style.background.color.set(inColor);
            style.cursor.setRaw(Style::CURSOR_TYPE_GRAB);
            style.cursor.set(WindowCursor::Grab);

            const float width  = inBox.right - inBox.left;
            const float height = inBox.bottom - inBox.top;

            setSize(width, height);
            setScale(width, height);

            if (!hasParent())
            {
                return;
            }

            const Vec2& origin = m_hierarchy.parent->getPosition();

            setPosition(origin.x + inBox.left, origin.y + inBox.top);
        }

        void DockHandle::hide()
        {
            m_depthBias = 0.0f;

            setSize(0.0f, 0.0f);
            setScale(0.0f, 0.0f);
        }
    }
}
