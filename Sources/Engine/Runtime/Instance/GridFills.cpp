#include "Chicane/Runtime/Instance.hpp"

#include <algorithm>
#include <array>

#include "Chicane/Box/Font.hpp"
#include "Chicane/Box/Font/Family.hpp"
#include "Chicane/Box/Font/Glyph.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Grid/Box.hpp"
#include "Chicane/Core/Color.hpp"
#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/Viewport.hpp"
#include "Chicane/Grid/Display.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Style/Background/Gradient.hpp"
#include "Chicane/Grid/Style/Computed.hpp"
#include "Chicane/Renderer/Draw/Poly/2D/Command/Fill.hpp"

namespace Chicane
{
    static std::shared_ptr<const Vertex::List> grid2QuadVertices()
    {
        static const std::shared_ptr<const Vertex::List> vertices = []()
        {
            auto   list = std::make_shared<Vertex::List>();
            Vertex vertex;

            vertex.uv       = Vec2(0.0f, 0.0f);
            vertex.position = Vec3(-0.5f, -0.5f, 0.0f);
            list->push_back(vertex);

            vertex.uv       = Vec2(1.0f, 0.0f);
            vertex.position = Vec3(0.5f, -0.5f, 0.0f);
            list->push_back(vertex);

            vertex.uv       = Vec2(1.0f, 1.0f);
            vertex.position = Vec3(0.5f, 0.5f, 0.0f);
            list->push_back(vertex);

            vertex.uv       = Vec2(0.0f, 1.0f);
            vertex.position = Vec3(-0.5f, 0.5f, 0.0f);
            list->push_back(vertex);

            return list;
        }();

        return vertices;
    }

    static std::shared_ptr<const Vertex::Indices> grid2QuadIndices()
    {
        static const std::shared_ptr<const Vertex::Indices> indices =
            std::make_shared<Vertex::Indices>(Vertex::Indices{0, 1, 2, 2, 3, 0});

        return indices;
    }

    static Vec4 colorToVec4(const Color::Rgba& inColor)
    {
        return Vec4(
            static_cast<float>(inColor.r),
            static_cast<float>(inColor.g),
            static_cast<float>(inColor.b),
            static_cast<float>(inColor.a)
        );
    }

    static Renderer::DrawPoly2DCommandFill makeFill(const Vec2& inViewSize, float inZ, const Vec4& inClip)
    {
        Renderer::DrawPoly2DCommandFill fill;
        fill.vertices            = grid2QuadVertices();
        fill.indices             = grid2QuadIndices();
        fill.instance.view       = inViewSize;
        fill.instance.transformX = Vec2::sRight();
        fill.instance.transformY = Vec2::sUp();
        fill.instance.clip       = inClip;
        fill.instance.innerClip  = Vec4::sSentinel();
        fill.instance.outerClip  = Vec4::sSentinel();
        fill.instance.position.z = inZ;

        return fill;
    }

    static void appendCached(
        Renderer::DrawPoly2DCommand& outCommand, const Renderer::DrawPoly2DCommandFill::List& inFills
    )
    {
        outCommand.fills.insert(outCommand.fills.end(), inFills.begin(), inFills.end());
    }

    static Vec4 clipFromBounds(const Bounds2D& inBounds)
    {
        if (inBounds.left <= -1.0e8f)
        {
            return Vec4::sSentinel();
        }

        return Vec4(inBounds.left, inBounds.top, inBounds.right, inBounds.bottom);
    }

    static void applyGradient(
        Renderer::DrawPoly2DInstance& outInstance, const Grid::StyleGradient& inGradient, float inOpacity
    )
    {
        if (!inGradient.isActive())
        {
            return;
        }

        const std::size_t count =
            std::min(inGradient.stops.size(), static_cast<std::size_t>(Grid::StyleGradient::MAX_STOPS));

        outInstance.gradientType      = static_cast<std::int32_t>(inGradient.type);
        outInstance.gradientStopCount = static_cast<std::int32_t>(count);
        outInstance.gradientAxis      = inGradient.axis;

        std::array<float, Grid::StyleGradient::MAX_STOPS> offsets = {};

        for (std::size_t i = 0; i < count; i++)
        {
            const Grid::StyleGradientStop& stop = inGradient.stops.at(i);

            outInstance.gradientStops.at(i) = Vec4(
                static_cast<float>(stop.color.r),
                static_cast<float>(stop.color.g),
                static_cast<float>(stop.color.b),
                static_cast<float>(stop.color.a) * std::clamp(inOpacity, 0.0f, 1.0f)
            );

            offsets.at(i) = stop.offset;
        }

        outInstance.gradientOffsets0 = Vec4(offsets.at(0), offsets.at(1), offsets.at(2), offsets.at(3));
        outInstance.gradientOffsets1 = Vec4(offsets.at(4), offsets.at(5), offsets.at(6), offsets.at(7));
    }

    static void appendComponentFill(
        Renderer::DrawPoly2DCommand& outCommand, const Vec2& inViewSize, Grid::Component* inNode
    )
    {
        if (!inNode || !inNode->isDisplayable() || inNode->isCulled())
        {
            return;
        }

        if (inNode->isDrawable())
        {
            const Grid::Primitive& primitive = inNode->getPrimitive();
            const Vec2             size      = inNode->getSize();
            const Vec2             position  = inNode->getDrawPosition();

            if (size.x > 0.0f && size.y > 0.0f)
            {
                const float                     opacity = inNode->getOpacity();
                const float                     z       = inNode->getDepth();
                Renderer::DrawPoly2DCommandFill fill =
                    makeFill(inViewSize, z, clipFromBounds(inNode->getOverflowClip()));

                fill.polygon           = primitive.reference.isEmpty() ? String("Box_Quad") : primitive.reference;
                fill.vertices          = primitive.getSharedVertices();
                fill.indices           = primitive.getSharedIndices();
                fill.instance.size     = size;
                fill.instance.scale    = inNode->getScale();
                fill.instance.offset   = inNode->getOffset();
                fill.instance.position = Vec3(position.x, position.y, z);
                fill.instance.color    = colorToVec4(inNode->getStyle().background.color.get());
                fill.instance.color.w *= std::clamp(opacity, 0.0f, 1.0f);
                fill.instance.filterBlur   = inNode->getFilterBlur();
                fill.instance.backdropBlur = inNode->getStyle().backdrop.blur.get();

                inNode->getPaintRadius(fill.instance.radiusX, fill.instance.radiusY);
                inNode->getOverflowRoundClips(
                    fill.instance.innerClip,
                    fill.instance.innerClipRadiusX,
                    fill.instance.innerClipRadiusY,
                    fill.instance.outerClip,
                    fill.instance.outerClipRadiusX,
                    fill.instance.outerClipRadiusY
                );

                const Grid::Style& style        = inNode->getStyle();
                const String       image        = !style.background.image.get().isEmpty() ? style.background.image.get()
                                                                                          : style.background.image.getRaw();
                const bool         bHasGradient = Grid::StyleGradient::sIsActive(style.background.gradients);

                Grid::Viewport* viewport = dynamic_cast<Grid::Viewport*>(inNode);

                if (viewport)
                {
                    fill.bHasTexture = true;
                    fill.texture     = viewport->target.isEmpty() ? Grid::Viewport::DEFAULT_TARGET : viewport->target;
                    fill.instance.color = Vec4(255.0f, 255.0f, 255.0f, 255.0f);
                }

                if (!viewport && !bHasGradient && !Grid::StyleGradient::sIsDeclaration(image) && !image.isEmpty())
                {
                    fill.bHasTexture    = true;
                    fill.texture        = image;
                    fill.instance.color = Vec4(255.0f, 255.0f, 255.0f, 255.0f);
                }

                if (!primitive.glyph.isEmpty())
                {
                    fill.glyph             = primitive.glyph;
                    fill.glyphOutline      = primitive.getSharedOutline();
                    fill.glyphMin          = primitive.outlineMin;
                    fill.glyphMax          = primitive.outlineMax;
                    fill.instance.dilation = primitive.dilation;
                }

                if (bHasGradient)
                {
                    if (Color::isVisible(style.background.color.get()) && fill.instance.color.w > 0.0f)
                    {
                        outCommand.fills.push_back(fill);
                    }

                    float layer = 0.0f;

                    for (auto it = style.background.gradients.rbegin(); it != style.background.gradients.rend(); ++it)
                    {
                        if (!it->isActive())
                        {
                            continue;
                        }

                        Renderer::DrawPoly2DCommandFill layerFill = fill;
                        layerFill.bHasTexture                     = false;
                        layerFill.texture                         = Renderer::Draw::InvalidReference;
                        layerFill.instance.position.z             = z + ((++layer) * 0.0001f);

                        applyGradient(layerFill.instance, *it, opacity);
                        outCommand.fills.push_back(std::move(layerFill));
                    }
                }
                else
                {
                    outCommand.fills.push_back(std::move(fill));
                }
            }
        }

        inNode->visitPaintChildren([&](Grid::Component* child) { appendComponentFill(outCommand, inViewSize, child); });
    }

    void Instance::appendGridFills(Renderer::DrawPoly2DCommand& outCommand, const Vec2& inViewSize, Grid::View* view)
    {
        if (!view)
        {
            return;
        }

        if (view->hasChildren())
        {
            appendComponentFill(outCommand, inViewSize, view);
            std::stable_sort(
                outCommand.fills.begin(),
                outCommand.fills.end(),
                [](const Renderer::DrawPoly2DCommandFill& inLeft, const Renderer::DrawPoly2DCommandFill& inRight)
                { return inLeft.instance.position.z < inRight.instance.position.z; }
            );

            return;
        }

        if (view != m_grid.fillView || !(inViewSize == m_grid.fillViewSize))
        {
            m_grid.fillCache.clear();

            m_grid.fillView     = view;
            m_grid.fillViewSize = inViewSize;
        }

        const Grid::DisplayList&  display = view->display();
        const Grid::Frame&        frame   = view->frame();
        const Chicane::Box::Font* font    = m_systems.box.findFont("Lexend", 400.0f);

        if (!font)
        {
            font = m_systems.box.load<Chicane::Box::Font>(Chicane::Box::Font::DEFAULT_SOURCE);
        }

        const Chicane::Box::FontFamily* family = font ? &font->getData() : nullptr;

        for (const Grid::DrawItem& item : display.items)
        {
            if (item.node == Grid::InvalidNode || item.node >= frame.style.size())
            {
                continue;
            }

            auto cached = m_grid.fillCache.find(item.id);

            if (cached != m_grid.fillCache.end() && cached->second.first == item.generation)
            {
                appendCached(outCommand, cached->second.second);

                continue;
            }

            const Grid::Computed& style = frame.style[item.node];
            const Grid::Box&      box   = frame.box[item.node];
            const float           z     = static_cast<float>(style.zIndex);
            const Vec4            clip  = style.overflow == Grid::Overflow::Hidden
                                              ? Vec4(box.x, box.y, box.x + box.w, box.y + box.h)
                                              : Vec4::sSentinel();

            Renderer::DrawPoly2DCommandFill::List built;

            if (item.kind == Grid::DrawKind::Quad)
            {
                if (item.payload >= display.quads.size())
                {
                    continue;
                }

                const Grid::Quad& quad = display.quads[item.payload];
                const Vec2        size(quad.max.x - quad.min.x, quad.max.y - quad.min.y);

                if (size.x <= 0.0f || size.y <= 0.0f)
                {
                    m_grid.fillCache[item.id] = {item.generation, {}};

                    continue;
                }

                Renderer::DrawPoly2DCommandFill fill = makeFill(inViewSize, z, clip);
                fill.polygon                         = "Box_Quad";
                fill.instance.size                   = size;
                fill.instance.scale                  = size;
                fill.instance.position               = Vec3(quad.min.x, quad.min.y, z);
                fill.instance.color                  = colorToVec4(quad.color);
                fill.instance.backdropBlur           = quad.backdropBlur;
                fill.instance.borderWidth =
                    Vec4(style.borderTop, style.borderRight, style.borderBottom, style.borderLeft);

                fill.instance.borderColorTop    = colorToVec4(style.borderColorTop);
                fill.instance.borderColorRight  = colorToVec4(style.borderColorRight);
                fill.instance.borderColorBottom = colorToVec4(style.borderColorBottom);
                fill.instance.borderColorLeft   = colorToVec4(style.borderColorLeft);

                if (item.node < view->document().tag.size() && view->document().tag[item.node].equals("Viewport"))
                {
                    String target = view->document().attr(item.node, "target").trim();

                    if (target.isEmpty())
                    {
                        target = "Screen";
                    }

                    fill.bHasTexture    = true;
                    fill.texture        = target;
                    fill.instance.color = Vec4(255.0f, 255.0f, 255.0f, 255.0f);
                }

                built.push_back(std::move(fill));
            }

            if (item.kind == Grid::DrawKind::GlyphRun && item.payload < display.glyphs.size() && family)
            {
                const Grid::GlyphDraw& run = display.glyphs[item.payload];

                if (!run.text.isEmpty() && run.fontSize > 0.0f)
                {
                    const float        fontSize = run.fontSize;
                    const float        dilation = 1.0f / fontSize;
                    const float        ascender = family->getAscender();
                    float              cursor   = run.origin.x;
                    const std::string& text     = run.text.toStandard();

                    for (unsigned char character : text)
                    {
                        const char32_t code = static_cast<char32_t>(character);

                        if (!family->hasGlyph(code))
                        {
                            cursor += fontSize * 0.5f;

                            continue;
                        }

                        const Chicane::Box::FontGlyph& glyph   = family->getGlyph(code);
                        const float                    advance = glyph.advance * fontSize;

                        if (glyph.name.isEmpty() || glyph.curves.empty())
                        {
                            cursor += advance;

                            continue;
                        }

                        const float height = glyph.height * fontSize;
                        const Vec2  min(glyph.boundsMin.x - dilation, glyph.boundsMin.y - dilation);
                        const Vec2  max(glyph.boundsMax.x + dilation, glyph.boundsMax.y + dilation);
                        const Vec2  visual((max.x - min.x) * fontSize, (max.y - min.y) * fontSize);
                        const float offsetX = ((min.x + max.x) * 0.5f * fontSize) - (advance * 0.5f);
                        const float offsetY =
                            (height * 0.5f) - (ascender * fontSize) + ((min.y + max.y) * 0.5f * fontSize);
                        const float centerX = cursor + (advance * 0.5f) + offsetX;
                        const float centerY = run.origin.y + (height * 0.5f) - offsetY;

                        Renderer::DrawPoly2DCommandFill fill = makeFill(inViewSize, z, clip);
                        fill.polygon                         = "Glyph_Quad";
                        fill.glyph                           = glyph.name;
                        fill.instance.size                   = Vec2(advance, height);
                        fill.instance.scale                  = visual;
                        fill.instance.position = Vec3(centerX - (advance * 0.5f), centerY - (height * 0.5f), z);
                        fill.instance.dilation = dilation;
                        fill.instance.color    = colorToVec4(run.color);
                        built.push_back(std::move(fill));

                        cursor += advance;
                    }
                }
            }

            appendCached(outCommand, built);

            m_grid.fillCache[item.id] = {item.generation, std::move(built)};
        }
    }
}
