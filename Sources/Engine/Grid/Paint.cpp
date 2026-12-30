#include "Chicane/Grid/Paint.hpp"

#include <algorithm>
#include <cmath>

#include "Chicane/Core/Color.hpp"

namespace Chicane
{
    namespace Grid
    {
        static std::uint32_t itemId(NodeId inId, DrawKind inKind)
        {
            return (inId << 4) | static_cast<std::uint32_t>(inKind);
        }

        static bool writeQuad(Frame& outFrame, NodeId inId, const Quad& inQuad)
        {
            std::uint32_t& slot = outFrame.quadIndex[inId];

            if (slot == NoSlot)
            {
                slot = static_cast<std::uint32_t>(outFrame.display.quads.size());

                outFrame.display.quads.push_back(inQuad);

                DrawItem item;
                item.id         = itemId(inId, DrawKind::Quad);
                item.kind       = DrawKind::Quad;
                item.node       = inId;
                item.generation = ++outFrame.generation[inId];
                item.payload    = slot;
                outFrame.display.items.push_back(item);

                return true;
            }

            if (slot < outFrame.display.quads.size() && outFrame.display.quads[slot] == inQuad)
            {
                return false;
            }

            outFrame.display.quads[slot] = inQuad;

            ++outFrame.generation[inId];

            for (DrawItem& item : outFrame.display.items)
            {
                if (item.node == inId && item.kind == DrawKind::Quad)
                {
                    item.generation = outFrame.generation[inId];
                    item.payload    = slot;

                    break;
                }
            }

            return true;
        }

        static bool hideQuad(Frame& outFrame, NodeId inId)
        {
            const std::uint32_t slot = outFrame.quadIndex[inId];

            if (slot == NoSlot || slot >= outFrame.display.quads.size())
            {
                return false;
            }

            const Quad empty;

            if (outFrame.display.quads[slot] == empty)
            {
                return false;
            }

            outFrame.display.quads[slot] = empty;

            ++outFrame.generation[inId];

            for (DrawItem& item : outFrame.display.items)
            {
                if (item.node == inId && item.kind == DrawKind::Quad)
                {
                    item.generation = outFrame.generation[inId];
                    item.payload    = slot;

                    break;
                }
            }

            return true;
        }

        static bool writeGlyph(Frame& outFrame, NodeId inId, const GlyphDraw& inGlyph)
        {
            std::uint32_t& slot = outFrame.glyphIndex[inId];

            if (slot == NoSlot)
            {
                slot = static_cast<std::uint32_t>(outFrame.display.glyphs.size());

                outFrame.display.glyphs.push_back(inGlyph);

                DrawItem item;
                item.id         = itemId(inId, DrawKind::GlyphRun);
                item.kind       = DrawKind::GlyphRun;
                item.node       = inId;
                item.generation = ++outFrame.generation[inId];
                item.payload    = slot;
                outFrame.display.items.push_back(item);

                return true;
            }

            if (slot < outFrame.display.glyphs.size() && outFrame.display.glyphs[slot] == inGlyph)
            {
                return false;
            }

            outFrame.display.glyphs[slot] = inGlyph;

            ++outFrame.generation[inId];

            for (DrawItem& item : outFrame.display.items)
            {
                if (item.node == inId && item.kind == DrawKind::GlyphRun)
                {
                    item.generation = outFrame.generation[inId];
                    item.payload    = slot;

                    break;
                }
            }

            return true;
        }

        static bool hideGlyph(Frame& outFrame, NodeId inId)
        {
            const std::uint32_t slot = outFrame.glyphIndex[inId];

            if (slot == NoSlot || slot >= outFrame.display.glyphs.size())
            {
                return false;
            }

            const GlyphDraw empty;

            if (outFrame.display.glyphs[slot] == empty)
            {
                return false;
            }

            outFrame.display.glyphs[slot] = empty;

            ++outFrame.generation[inId];

            for (DrawItem& item : outFrame.display.items)
            {
                if (item.node == inId && item.kind == DrawKind::GlyphRun)
                {
                    item.generation = outFrame.generation[inId];
                    item.payload    = slot;

                    break;
                }
            }

            return true;
        }

        static Color::Rgba withOpacity(const Color::Rgba& inColor, float inOpacity)
        {
            Color::Rgba color = inColor;
            color.a =
                static_cast<std::uint8_t>(std::max(0.0f, std::min(255.0f, static_cast<float>(inColor.a) * inOpacity)));

            return color;
        }

        static bool paintSelf(Document& inDocument, Frame& outFrame, NodeId inId, float inOpacity)
        {
            if (!outFrame.alive(inId) || outFrame.visible[inId] == 0)
            {
                const bool bQuad  = hideQuad(outFrame, inId);
                const bool bGlyph = hideGlyph(outFrame, inId);

                return bQuad || bGlyph;
            }

            const Computed& style = outFrame.style[inId];

            if (style.display == Display::None || inDocument.kind[inId] == Kind::Pool ||
                style.display == Display::Contents)
            {
                const bool bQuad  = hideQuad(outFrame, inId);
                const bool bGlyph = hideGlyph(outFrame, inId);

                return bQuad || bGlyph;
            }

            const float   opacity   = inOpacity * style.opacity;
            bool          bChanged  = false;
            const Box&    box       = outFrame.box[inId];
            const String& tag       = inDocument.tag[inId];
            const bool    bViewport = tag.equals("Viewport");
            const bool    bIcon     = tag.equals("Icon", "Svg") || tag.endsWith("Logo");
            const bool    bBorder   = style.borderTop > 0.0f || style.borderRight > 0.0f || style.borderBottom > 0.0f ||
                                 style.borderLeft > 0.0f;
            const Color::Rgba fill =
                bViewport ? Color::Rgba(255, 255, 255, 255)
                          : (bIcon && !Color::isVisible(style.background) ? withOpacity(style.color, opacity)
                                                                          : withOpacity(style.background, opacity));

            if (opacity > 0.0f && (bViewport || bBorder || Color::isVisible(fill) || style.backdropBlur > 0.0f))
            {
                Quad quad;
                quad.min          = Vec2(box.x, box.y);
                quad.max          = Vec2(box.x + box.w, box.y + box.h);
                quad.color        = fill;
                quad.backdropBlur = style.backdropBlur * opacity;
                bChanged          = writeQuad(outFrame, inId, quad) || bChanged;
            }
            else
            {
                bChanged = hideQuad(outFrame, inId) || bChanged;
            }

            if (inDocument.kind[inId] == Kind::Text && !inDocument.boundText[inId].isEmpty())
            {
                float padL = resolveLength(style.padding.left, box.w, true, style.fontSize, outFrame.viewport);
                float padT = resolveLength(style.padding.top, box.h, true, style.fontSize, outFrame.viewport);

                if (padL < 0.0f)
                {
                    padL = 0.0f;
                }

                if (padT < 0.0f)
                {
                    padT = 0.0f;
                }

                GlyphDraw glyph;
                glyph.origin   = Vec2(box.x + padL, box.y + padT);
                glyph.color    = withOpacity(style.color, opacity);
                glyph.fontSize = style.fontSize;
                glyph.text     = inDocument.boundText[inId];

                if (opacity > 0.0f && Color::isVisible(glyph.color))
                {
                    bChanged = writeGlyph(outFrame, inId, glyph) || bChanged;
                }
                else
                {
                    bChanged = hideGlyph(outFrame, inId) || bChanged;
                }
            }
            else
            {
                bChanged = hideGlyph(outFrame, inId) || bChanged;
            }

            return bChanged;
        }

        static bool hideTree(Frame& outFrame, NodeId inId)
        {
            if (!outFrame.alive(inId))
            {
                return false;
            }

            bool bChanged = hideQuad(outFrame, inId);
            bChanged      = hideGlyph(outFrame, inId) || bChanged;

            outFrame.eachChild(inId, [&](NodeId child) { bChanged = hideTree(outFrame, child) || bChanged; });

            outFrame.clear(inId, DirtyBit::Paint | DirtyBit::PaintDesc);

            return bChanged;
        }

        static bool walkPaint(Document& inDocument, Frame& outFrame, NodeId inId, float inOpacity, bool bForce = false)
        {
            if (!outFrame.alive(inId))
            {
                return false;
            }

            const Dirty flags = outFrame.dirty[inId];

            if (!bForce && (flags & (DirtyBit::Paint | DirtyBit::PaintDesc)) == 0)
            {
                return false;
            }

            if (outFrame.visible[inId] == 0 || outFrame.style[inId].display == Display::None)
            {
                return hideTree(outFrame, inId);
            }

            const float opacity  = inOpacity * outFrame.style[inId].opacity;
            bool        bChanged = false;
            const bool  bSelf    = bForce || (flags & DirtyBit::Paint) != 0;

            if (bSelf)
            {
                bChanged = paintSelf(inDocument, outFrame, inId, inOpacity) || bChanged;
            }

            if (bSelf || (flags & DirtyBit::PaintDesc) != 0)
            {
                outFrame.eachChild(
                    inId,
                    [&](NodeId child) { bChanged = walkPaint(inDocument, outFrame, child, opacity, bSelf) || bChanged; }
                );
            }

            outFrame.clear(inId, DirtyBit::Paint | DirtyBit::PaintDesc);

            return bChanged;
        }

        bool paint(Document& outDocument, Frame& outFrame, NodeId inRoot)
        {
            if (inRoot == InvalidNode || !outFrame.alive(inRoot))
            {
                return false;
            }

            if ((outFrame.dirty[inRoot] & (DirtyBit::Paint | DirtyBit::PaintDesc)) == 0 && !outFrame.bDisplayMutated)
            {
                return false;
            }

            bool bChanged            = outFrame.bDisplayMutated;
            outFrame.bDisplayMutated = false;

            if ((outFrame.dirty[inRoot] & (DirtyBit::Paint | DirtyBit::PaintDesc)) != 0)
            {
                bChanged = walkPaint(outDocument, outFrame, inRoot, 1.0f) || bChanged;
            }

            if (bChanged)
            {
                std::stable_sort(
                    outFrame.display.items.begin(),
                    outFrame.display.items.end(),
                    [&](const DrawItem& inLeft, const DrawItem& inRight)
                    { return outFrame.style[inLeft.node].zIndex < outFrame.style[inRight.node].zIndex; }
                );
            }

            return bChanged;
        }
    }
}
