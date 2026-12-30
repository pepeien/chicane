#include "Chicane/Grid/Component/Text/Glyph.hpp"

namespace Chicane
{
    namespace Grid
    {
        TextGlyph::TextGlyph()
            : Component(TAG_ID),
              m_glyph(nullptr),
              m_advance(0.0f),
              m_dilation(0.0f),
              m_relative(Vec2::sZero())
        {}

        bool TextGlyph::isDrawable() const
        {
            if (!hasParent() || !m_hierarchy.parent->isDisplayable() || m_hierarchy.parent->isCulled() ||
                m_glyph == nullptr || m_glyph->curves.empty())
            {
                return false;
            }

            return isVisible() && isSolid() && hasPrimitive();
        }

        bool TextGlyph::isHitTarget() const
        {
            return false;
        }

        void TextGlyph::refreshPrimitive()
        {
            if (m_glyph == nullptr || m_glyph->curves.empty())
            {
                clearPrimitive();

                return;
            }

            Primitive primitive;
            primitive.reference = QUAD_ID;
            primitive.glyph     = m_glyph->name;
            primitive.dilation  = m_dilation;
            primitive.indices   = {0, 1, 2, 2, 3, 0};

            Vertex vertex;

            // Bottom Left
            vertex.uv.x       = 0.0f;
            vertex.uv.y       = 0.0f;
            vertex.position.x = -0.5f;
            vertex.position.y = -0.5f;
            primitive.vertices.push_back(vertex);

            // Bottom Right
            vertex.uv.x       = 1.0f;
            vertex.uv.y       = 0.0f;
            vertex.position.x = 0.5f;
            vertex.position.y = -0.5f;
            primitive.vertices.push_back(vertex);

            // Top Right
            vertex.uv.x       = 1.0f;
            vertex.uv.y       = 1.0f;
            vertex.position.x = 0.5f;
            vertex.position.y = 0.5f;
            primitive.vertices.push_back(vertex);

            // Top Left
            vertex.uv.x       = 0.0f;
            vertex.uv.y       = 1.0f;
            vertex.position.x = -0.5f;
            vertex.position.y = 0.5f;
            primitive.vertices.push_back(vertex);

            setPrimitive(primitive);
        }

        void TextGlyph::refreshStyleRuleset()
        {
            return;
        }

        bool TextGlyph::isLive() const
        {
            return m_glyph != nullptr;
        }

        void TextGlyph::configure(
            const Chicane::Box::FontGlyph* inGlyph,
            float                          inFontSize,
            float                          inLetterSpacing,
            const Color::Rgba&             inColor,
            const Vec2&                    inRelative,
            float                          inAscender
        )
        {
            m_glyph = inGlyph;

            if (m_glyph == nullptr || inFontSize <= 0.0f)
            {
                clear();

                return;
            }

            style.background.color.set(inColor);

            const float scale    = inFontSize;
            const float height   = m_glyph->height * scale;
            const float advance  = (m_glyph->advance + inLetterSpacing) * scale;
            const float ascender = inAscender * scale;

            m_dilation = QUAD_DILATION / scale;

            const Vec2 min(m_glyph->boundsMin.x - m_dilation, m_glyph->boundsMin.y - m_dilation);
            const Vec2 max(m_glyph->boundsMax.x + m_dilation, m_glyph->boundsMax.y + m_dilation);

            setScale((max.x - min.x) * scale, (max.y - min.y) * scale);
            setSize(advance, height);
            setOffset(
                ((min.x + max.x) * 0.5f * scale) - (advance * 0.5f),
                (height * 0.5f) - ascender + ((min.y + max.y) * 0.5f * scale)
            );

            style.width.value.set(advance);
            style.height.value.set(height);

            m_advance  = advance;
            m_relative = inRelative;

            refreshPrimitive();
        }

        void TextGlyph::clear()
        {
            m_glyph    = nullptr;
            m_advance  = 0.0f;
            m_dilation = 0.0f;
            m_relative = Vec2::sZero();

            clearPrimitive();

            setSize(0.0f, 0.0f);
        }

        float TextGlyph::getAdvance() const
        {
            return m_advance;
        }

        const Vec2& TextGlyph::getRelative() const
        {
            return m_relative;
        }

        void TextGlyph::setRelative(const Vec2& inValue)
        {
            m_relative = inValue;
        }

        void TextGlyph::syncPosition()
        {
            if (!hasParent())
            {
                return;
            }

            const Component* parent      = getParent();
            const Style&     parentStyle = parent->getStyle();
            const Vec2       next =
                parent->getPosition() + Vec2(parentStyle.insetLeft(), parentStyle.insetTop()) + m_relative;

            const Vec2& current = getTranslation();

            if (current.x == next.x && current.y == next.y)
            {
                return;
            }

            setPosition(next);
            refreshBounds();
        }
    }
}
