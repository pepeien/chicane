#include "Chicane/Grid/Layout.hpp"

#include <algorithm>
#include <vector>

#include "Chicane/Box/Font/Family.hpp"
#include "Chicane/Box/Font/Glyph.hpp"

namespace Chicane
{
    namespace Grid
    {
        static float resolved(
            const Length& inLength,
            float         inParent,
            bool          bParentDefinite,
            float         inFontSize,
            bool          bAutoZero,
            const Vec2&   inViewport,
            bool          bClampNegative = true
        )
        {
            if (inLength.isAuto())
            {
                return bAutoZero ? 0.0f : -1.0f;
            }

            const float value = resolveLength(inLength, inParent, bParentDefinite, inFontSize, inViewport);
            return value < 0.0f && bClampNegative ? 0.0f : value;
        }

        static void measureGlyphs(
            GlyphRun&                       outRun,
            const String&                   inText,
            float                           inFontSize,
            const Chicane::Box::FontFamily* inFont
        )
        {
            outRun.text     = inText;
            outRun.fontSize = inFontSize;
            outRun.glyphs.clear();
            outRun.width  = 0.0f;
            outRun.height = inFontSize * 1.2f;

            if (inFont)
            {
                float line = inFont->getLineHeight();
                if (line <= 0.0f)
                {
                    line = inFont->getAscender() - inFont->getDescender();
                }
                if (line > 0.0f)
                {
                    outRun.height = line * inFontSize;
                }
            }

            const std::string& source = inText.toStandard();
            outRun.glyphs.reserve(source.size());
            for (unsigned char character : source)
            {
                Glyph glyph;
                glyph.code = character;
                if (inFont && inFont->hasGlyph(static_cast<char32_t>(character)))
                {
                    glyph.advance = inFont->getGlyph(static_cast<char32_t>(character)).advance * inFontSize;
                }
                else
                {
                    glyph.advance = character == ' ' ? inFontSize * 0.33f : inFontSize * 0.55f;
                }

                outRun.width += glyph.advance;
                outRun.glyphs.push_back(glyph);
            }
        }

        static bool isOutOfFlow(const Frame& inFrame, NodeId inId)
        {
            const Computed& style = inFrame.style[inId];
            return style.position == Position::Absolute || style.bEscape;
        }

        static void collectVisual(
            const Document&      inDocument,
            const Frame&         inFrame,
            NodeId               inId,
            std::vector<NodeId>& outNodes
        )
        {
            inFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    if (!inFrame.alive(child) || inFrame.visible[child] == 0)
                    {
                        return;
                    }

                    if (inFrame.style[child].display == Display::None)
                    {
                        return;
                    }

                    if (inDocument.kind[child] == Kind::Pool || inFrame.style[child].display == Display::Contents)
                    {
                        collectVisual(inDocument, inFrame, child, outNodes);
                        return;
                    }

                    outNodes.push_back(child);
                }
            );
        }

        static void shiftTree(Frame& outFrame, NodeId inId, float inX, float inY)
        {
            if (inX == 0.0f && inY == 0.0f)
            {
                return;
            }

            outFrame.box[inId].x += inX;
            outFrame.box[inId].y += inY;
            if (outFrame.style[inId].overflow == Overflow::Hidden)
            {
                outFrame.clip[inId] = outFrame.box[inId];
            }

            outFrame.mark(inId, DirtyBit::Paint);
            outFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    shiftTree(outFrame, child, inX, inY);
                }
            );
        }

        static Box paddingBox(const Frame& inFrame, NodeId inId)
        {
            if (inId == InvalidNode || !inFrame.alive(inId))
            {
                return Box { 0.0f, 0.0f, inFrame.viewport.x, inFrame.viewport.y };
            }

            const Box&      box      = inFrame.box[inId];
            const Computed& style    = inFrame.style[inId];
            const float     fontSize = style.fontSize;
            const float     padL     = resolved(style.padding.left, box.w, true, fontSize, true, inFrame.viewport);
            const float     padR     = resolved(style.padding.right, box.w, true, fontSize, true, inFrame.viewport);
            const float     padT     = resolved(style.padding.top, box.h, true, fontSize, true, inFrame.viewport);
            const float     padB     = resolved(style.padding.bottom, box.h, true, fontSize, true, inFrame.viewport);

            return Box {
                box.x + padL,
                box.y + padT,
                (std::max)(0.0f, box.w - padL - padR),
                (std::max)(0.0f, box.h - padT - padB)
            };
        }

        static void layoutNode(
            Document&                       outDocument,
            Frame&                          outFrame,
            NodeId                          inId,
            float                           inX,
            float                           inY,
            float                           inAvailW,
            float                           inAvailH,
            bool                            bWidthDefinite,
            bool                            bHeightDefinite,
            const Chicane::Box::FontFamily* inFont
        );

        static void applyAutoStartMargins(
            Frame&                     outFrame,
            const std::vector<NodeId>& inChildren,
            bool                       bColumn,
            float                      inRoom
        )
        {
            if (inRoom <= 0.0f)
            {
                return;
            }

            int autoCount = 0;
            for (NodeId child : inChildren)
            {
                const Length& start = bColumn ? outFrame.style[child].margin.top
                                              : outFrame.style[child].margin.left;
                const Length& end   = bColumn ? outFrame.style[child].margin.bottom
                                              : outFrame.style[child].margin.right;
                if (start.isAuto())
                {
                    ++autoCount;
                }
                if (end.isAuto())
                {
                    ++autoCount;
                }
            }

            if (autoCount == 0)
            {
                return;
            }

            const float share    = inRoom / static_cast<float>(autoCount);
            float       injected = 0.0f;
            for (NodeId child : inChildren)
            {
                const Length& start = bColumn ? outFrame.style[child].margin.top
                                              : outFrame.style[child].margin.left;
                const Length& end   = bColumn ? outFrame.style[child].margin.bottom
                                              : outFrame.style[child].margin.right;
                if (start.isAuto())
                {
                    injected += share;
                }

                if (bColumn)
                {
                    shiftTree(outFrame, child, 0.0f, injected);
                }
                else
                {
                    shiftTree(outFrame, child, injected, 0.0f);
                }

                if (end.isAuto())
                {
                    injected += share;
                }
            }
        }

        static void applyAutoCrossMargins(
            Frame& outFrame, const std::vector<NodeId>& inChildren, bool bColumn, const Box& inInner
        )
        {
            for (NodeId child : inChildren)
            {
                const Computed& style = outFrame.style[child];
                const Box&      box   = outFrame.box[child];
                float           dx    = 0.0f;
                float           dy    = 0.0f;
                if (bColumn)
                {
                    const bool bStart = style.margin.left.isAuto();
                    const bool bEnd   = style.margin.right.isAuto();
                    if (!bStart && !bEnd)
                    {
                        continue;
                    }

                    const float leftover = (std::max)(0.0f, inInner.w - box.w);
                    if (bStart && bEnd)
                    {
                        dx = leftover * 0.5f;
                    }
                    else if (bStart)
                    {
                        dx = leftover;
                    }
                }
                else
                {
                    const bool bStart = style.margin.top.isAuto();
                    const bool bEnd   = style.margin.bottom.isAuto();
                    if (!bStart && !bEnd)
                    {
                        continue;
                    }

                    const float leftover = (std::max)(0.0f, inInner.h - box.h);
                    if (bStart && bEnd)
                    {
                        dy = leftover * 0.5f;
                    }
                    else if (bStart)
                    {
                        dy = leftover;
                    }
                }

                shiftTree(outFrame, child, dx, dy);
            }
        }

        static void applyFlexGrow(
            Document&                       outDocument,
            Frame&                          outFrame,
            const std::vector<NodeId>&      inFlow,
            bool                            bColumn,
            float                           inRoom,
            const Chicane::Box::FontFamily* inFont
        )
        {
            if (inRoom <= 0.0f || inFlow.empty())
            {
                return;
            }

            float growSum = 0.0f;
            for (NodeId child : inFlow)
            {
                growSum += (std::max)(0.0f, outFrame.style[child].flexGrow);
            }

            if (growSum <= 0.0f)
            {
                return;
            }

            float shift = 0.0f;
            for (NodeId child : inFlow)
            {
                const float extra = inRoom * ((std::max)(0.0f, outFrame.style[child].flexGrow) / growSum);
                if (bColumn)
                {
                    shiftTree(outFrame, child, 0.0f, shift);
                }
                else
                {
                    shiftTree(outFrame, child, shift, 0.0f);
                }

                if (extra > 0.0f)
                {
                    const Box& box = outFrame.box[child];
                    layoutNode(
                        outDocument,
                        outFrame,
                        child,
                        box.x,
                        box.y,
                        bColumn ? box.w : box.w + extra,
                        bColumn ? box.h + extra : box.h,
                        true,
                        true,
                        inFont
                    );
                }

                shift += extra;
            }
        }

        static void layoutOutOfFlow(
            Document&                       outDocument,
            Frame&                          outFrame,
            NodeId                          inId,
            const Box&                      inInner,
            const Chicane::Box::FontFamily* inFont
        )
        {
            const Computed& style    = outFrame.style[inId];
            const float     fontSize = style.fontSize;
            const Vec2&     viewport = outFrame.viewport;
            const float     insetL   = style.left.isAuto()
                                           ? -1.0f
                                           : resolved(style.left, inInner.w, true, fontSize, true, viewport);
            const float     insetR   = style.right.isAuto()
                                           ? -1.0f
                                           : resolved(style.right, inInner.w, true, fontSize, true, viewport);
            const float     insetT   = style.top.isAuto()
                                           ? -1.0f
                                           : resolved(style.top, inInner.h, true, fontSize, true, viewport);
            const float     insetB   = style.bottom.isAuto()
                                           ? -1.0f
                                           : resolved(style.bottom, inInner.h, true, fontSize, true, viewport);
            const float     mL = style.margin.left.isAuto()
                                     ? 0.0f
                                     : resolved(style.margin.left, inInner.w, true, fontSize, true, viewport, false);
            const float     mR = style.margin.right.isAuto()
                                     ? 0.0f
                                     : resolved(style.margin.right, inInner.w, true, fontSize, true, viewport, false);
            const float     mT = style.margin.top.isAuto()
                                     ? 0.0f
                                     : resolved(style.margin.top, inInner.h, true, fontSize, true, viewport, false);
            const float     mB = style.margin.bottom.isAuto()
                                     ? 0.0f
                                     : resolved(style.margin.bottom, inInner.h, true, fontSize, true, viewport, false);

            const bool  bFillW = insetL >= 0.0f && insetR >= 0.0f && style.width.isAuto();
            const bool  bFillH = insetT >= 0.0f && insetB >= 0.0f && style.height.isAuto();
            const float x      = inInner.x + (insetL >= 0.0f ? insetL : 0.0f);
            const float y      = inInner.y + (insetT >= 0.0f ? insetT : 0.0f);
            const float passW  = bFillW ? (std::max)(0.0f, inInner.w - (insetL >= 0.0f ? insetL : 0.0f) -
                                                              (insetR >= 0.0f ? insetR : 0.0f))
                                        : inInner.w;
            const float passH  = bFillH ? (std::max)(0.0f, inInner.h - (insetT >= 0.0f ? insetT : 0.0f) -
                                                              (insetB >= 0.0f ? insetB : 0.0f))
                                        : inInner.h;

            layoutNode(
                outDocument,
                outFrame,
                inId,
                x + mL,
                y + mT,
                (std::max)(0.0f, passW - mL - mR),
                (std::max)(0.0f, passH - mT - mB),
                bFillW || !style.width.isAuto(),
                bFillH || !style.height.isAuto(),
                inFont
            );

            const Box&  box       = outFrame.box[inId];
            const float leftoverW = (std::max)(0.0f, inInner.w - mL - mR - box.w -
                                                         (insetL >= 0.0f ? insetL : 0.0f) -
                                                         (insetR >= 0.0f ? insetR : 0.0f));
            const float leftoverH = (std::max)(0.0f, inInner.h - mT - mB - box.h -
                                                         (insetT >= 0.0f ? insetT : 0.0f) -
                                                         (insetB >= 0.0f ? insetB : 0.0f));
            float       dx        = 0.0f;
            float       dy        = 0.0f;
            if (insetL < 0.0f && insetR >= 0.0f)
            {
                dx = (inInner.x + inInner.w - insetR - mR - box.w) - box.x;
            }
            else if (insetL < 0.0f && insetR < 0.0f)
            {
                if (style.margin.left.isAuto() && style.margin.right.isAuto())
                {
                    dx = leftoverW * 0.5f;
                }
                else if (style.margin.left.isAuto())
                {
                    dx = leftoverW;
                }
            }

            if (insetT < 0.0f && insetB >= 0.0f)
            {
                dy = (inInner.y + inInner.h - insetB - mB - box.h) - box.y;
            }
            else if (insetT < 0.0f && insetB < 0.0f)
            {
                if (style.margin.top.isAuto() && style.margin.bottom.isAuto())
                {
                    dy = leftoverH * 0.5f;
                }
                else if (style.margin.top.isAuto())
                {
                    dy = leftoverH;
                }
            }

            shiftTree(outFrame, inId, dx, dy);
        }

        static void layoutNode(
            Document&                       outDocument,
            Frame&                          outFrame,
            NodeId                          inId,
            float                           inX,
            float                           inY,
            float                           inAvailW,
            float                           inAvailH,
            bool                            bWidthDefinite,
            bool                            bHeightDefinite,
            const Chicane::Box::FontFamily* inFont
        )
        {
            const Box       previous = outFrame.box[inId];
            const Computed& style    = outFrame.style[inId];
            const float     fontSize = style.fontSize;

            auto writeBox = [&](const Box& inBox)
            {
                outFrame.box[inId]  = inBox;
                outFrame.clip[inId] = inBox;

                if (!(outFrame.box[inId] == previous))
                {
                    outFrame.mark(inId, DirtyBit::Paint);
                }
            };

            if (outFrame.visible[inId] == 0 || style.display == Display::None)
            {
                writeBox(Box { inX, inY, 0.0f, 0.0f });
                return;
            }

            if (outDocument.kind[inId] == Kind::Pool || style.display == Display::Contents)
            {
                writeBox(Box { inX, inY, 0.0f, 0.0f });
                return;
            }

            const Vec2& viewport = outFrame.viewport;
            float width = resolveLength(style.width, inAvailW, bWidthDefinite, fontSize, viewport);
            float height = resolveLength(style.height, inAvailH, bHeightDefinite, fontSize, viewport);
            bool  bHasW  = width >= 0.0f;
            bool  bHasH  = height >= 0.0f;

            const NodeId parent      = outFrame.parent[inId];
            const bool   bParentRow  = parent != InvalidNode &&
                                     outFrame.style[parent].flexDirection == FlexDirection::Row;
            if (style.flexGrow > 0.0f && parent != InvalidNode)
            {
                if (bParentRow)
                {
                    width = -1.0f;
                    bHasW = false;
                }
                else
                {
                    height = -1.0f;
                    bHasH  = false;
                }
            }
            const bool   bAutoMarginX =
                style.margin.left.isAuto() && style.margin.right.isAuto();
            if (!bHasW && bWidthDefinite && outDocument.kind[inId] != Kind::Text &&
                style.width.isAuto() && !bParentRow && !bAutoMarginX)
            {
                width = (std::max)(0.0f, inAvailW);
                bHasW = true;
            }

            if (!bHasH && bHeightDefinite && style.height.isAuto() &&
                (outFrame.parent[inId] == InvalidNode || isOutOfFlow(outFrame, inId) ||
                 outDocument.tag[inId].equals("Viewport")))
            {
                height = (std::max)(0.0f, inAvailH);
                bHasH  = true;
            }

            if (!bHasW && bWidthDefinite && style.width.isAuto() &&
                outDocument.tag[inId].equals("Viewport"))
            {
                width = (std::max)(0.0f, inAvailW);
                bHasW = true;
            }

            std::vector<NodeId> visual;
            collectVisual(outDocument, outFrame, inId, visual);

            std::vector<NodeId> flow;
            std::vector<NodeId> abs;
            for (NodeId child : visual)
            {
                if (isOutOfFlow(outFrame, child))
                {
                    abs.push_back(child);
                    continue;
                }

                flow.push_back(child);
            }

            if (!bHasH && bHeightDefinite && style.height.isAuto() && flow.empty() && !abs.empty())
            {
                height = (std::max)(0.0f, inAvailH);
                bHasH  = true;
            }

            if (!bHasW && bWidthDefinite && style.width.isAuto() && flow.empty() && !abs.empty())
            {
                width = (std::max)(0.0f, inAvailW);
                bHasW = true;
            }

            const float padL = resolved(style.padding.left, inAvailW, bWidthDefinite, fontSize, true, viewport);
            const float padR = resolved(style.padding.right, inAvailW, bWidthDefinite, fontSize, true, viewport);
            const float padT = resolved(style.padding.top, inAvailH, bHeightDefinite, fontSize, true, viewport);
            const float padB = resolved(style.padding.bottom, inAvailH, bHeightDefinite, fontSize, true, viewport);
            const float padX = padL + padR;
            const float padY = padT + padB;

            if (outDocument.kind[inId] == Kind::Text)
            {
                measureGlyphs(outDocument.glyphs[inId], outDocument.boundText[inId], fontSize, inFont);
                if (!bHasW)
                {
                    width = outDocument.glyphs[inId].width + padX;
                }
                if (!bHasH)
                {
                    height = outDocument.glyphs[inId].height + padY;
                }

                writeBox(Box { inX, inY, width, height });
                return;
            }

            const bool  bColumn    = style.flexDirection != FlexDirection::Row;
            const bool  bInnerWDef = bHasW || bWidthDefinite;
            const bool  bInnerHDef = bHasH || bHeightDefinite;
            const float innerW     = bHasW ? (std::max)(0.0f, width - padX)
                                           : (bInnerWDef ? (std::max)(0.0f, inAvailW - padX) : 0.0f);
            const float innerH     = bHasH ? (std::max)(0.0f, height - padY)
                                           : (bInnerHDef ? (std::max)(0.0f, inAvailH - padY) : 0.0f);
            const float gapMain    = resolved(
                bColumn ? style.gapY : style.gapX,
                bColumn ? innerH : innerW,
                bColumn ? bInnerHDef : bInnerWDef,
                fontSize,
                true,
                viewport
            );

            float cursorX  = inX + padL;
            float cursorY  = inY + padT;
            float maxCross = 0.0f;

            for (std::size_t index = 0; index < flow.size(); ++index)
            {
                const NodeId    child      = flow[index];
                const Computed& childStyle = outFrame.style[child];
                const float     mL = childStyle.margin.left.isAuto()
                                         ? 0.0f
                                         : resolved(
                                               childStyle.margin.left,
                                               innerW,
                                               bInnerWDef,
                                               childStyle.fontSize,
                                               true,
                                               viewport,
                                               false
                                           );
                const float     mR = childStyle.margin.right.isAuto()
                                         ? 0.0f
                                         : resolved(
                                               childStyle.margin.right,
                                               innerW,
                                               bInnerWDef,
                                               childStyle.fontSize,
                                               true,
                                               viewport,
                                               false
                                           );
                const float     mT = childStyle.margin.top.isAuto()
                                         ? 0.0f
                                         : resolved(
                                               childStyle.margin.top,
                                               innerH,
                                               bInnerHDef,
                                               childStyle.fontSize,
                                               true,
                                               viewport,
                                               false
                                           );
                const float     mB = childStyle.margin.bottom.isAuto()
                                         ? 0.0f
                                         : resolved(
                                               childStyle.margin.bottom,
                                               innerH,
                                               bInnerHDef,
                                               childStyle.fontSize,
                                               true,
                                               viewport,
                                               false
                                           );
                const float remainingW = bColumn ? innerW - mL - mR
                                                 : (inX + padL + innerW) - (cursorX + mL + mR);
                const float remainingH = bColumn ? innerH - mT - mB
                                                 : innerH - mT - mB;

                layoutNode(
                    outDocument,
                    outFrame,
                    child,
                    cursorX + mL,
                    cursorY + mT,
                    (std::max)(0.0f, remainingW),
                    (std::max)(0.0f, remainingH),
                    bInnerWDef,
                    bInnerHDef,
                    inFont
                );

                const Box& childBox = outFrame.box[child];
                if (bColumn)
                {
                    cursorY += mT + childBox.h + mB;
                    if (index + 1 < flow.size())
                    {
                        cursorY += gapMain;
                    }
                    maxCross = (std::max)(maxCross, mL + childBox.w + mR);
                }
                else
                {
                    cursorX += mL + childBox.w + mR;
                    if (index + 1 < flow.size())
                    {
                        cursorX += gapMain;
                    }
                    maxCross = (std::max)(maxCross, mT + childBox.h + mB);
                }
            }

            if (!bHasW)
            {
                width = bColumn ? maxCross + padX : (cursorX - (inX + padL) + padX);
            }
            if (!bHasH)
            {
                height = bColumn ? (cursorY - (inY + padT) + padY) : maxCross + padY;
            }

            writeBox(Box { inX, inY, (std::max)(0.0f, width), (std::max)(0.0f, height) });

            const float packed = bColumn ? (cursorY - (inY + padT)) : (cursorX - (inX + padL));
            float       room   = (std::max)(0.0f, (bColumn ? height - padY : width - padX) - packed);
            applyFlexGrow(outDocument, outFrame, flow, bColumn, room, inFont);

            float packedAfter = 0.0f;
            if (!flow.empty())
            {
                const Box& first = outFrame.box[flow.front()];
                const Box& last  = outFrame.box[flow.back()];
                packedAfter      = bColumn ? (last.y + last.h - first.y) : (last.x + last.w - first.x);
            }

            room = (std::max)(0.0f, (bColumn ? height - padY : width - padX) - packedAfter);
            applyAutoStartMargins(outFrame, flow, bColumn, room);

            const Box inner {
                inX + padL,
                inY + padT,
                (std::max)(0.0f, width - padX),
                (std::max)(0.0f, height - padY)
            };
            applyAutoCrossMargins(outFrame, flow, bColumn, inner);

            for (NodeId child : abs)
            {
                layoutOutOfFlow(outDocument, outFrame, child, inner, inFont);
            }
        }

        static void clearLayout(Frame& outFrame, NodeId inId)
        {
            if (!outFrame.alive(inId))
            {
                return;
            }

            outFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    clearLayout(outFrame, child);
                }
            );
            outFrame.clear(inId, DirtyBit::Layout | DirtyBit::LayoutDesc);
        }

        static bool hasInFlowLayout(const Frame& inFrame, NodeId inId, bool bRoot)
        {
            if (!inFrame.alive(inId))
            {
                return false;
            }

            const Dirty flags = inFrame.dirty[inId];
            if ((flags & DirtyBit::Layout) && !bRoot && !isOutOfFlow(inFrame, inId))
            {
                return true;
            }

            if ((flags & DirtyBit::LayoutDesc) == 0)
            {
                return false;
            }

            bool bFound = false;
            inFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    if (!bFound && hasInFlowLayout(inFrame, child, false))
                    {
                        bFound = true;
                    }
                }
            );

            return bFound;
        }

        static void patchAbsolute(
            Document&                       outDocument,
            Frame&                          outFrame,
            NodeId                          inId,
            const Chicane::Box::FontFamily* inFont
        )
        {
            if (!outFrame.alive(inId))
            {
                return;
            }

            const Dirty flags = outFrame.dirty[inId];
            if ((flags & (DirtyBit::Layout | DirtyBit::LayoutDesc)) == 0)
            {
                return;
            }

            if (flags & DirtyBit::Layout)
            {
                layoutOutOfFlow(
                    outDocument, outFrame, inId, paddingBox(outFrame, outFrame.parent[inId]), inFont
                );
                clearLayout(outFrame, inId);
                return;
            }

            outFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    patchAbsolute(outDocument, outFrame, child, inFont);
                }
            );
            outFrame.clear(inId, DirtyBit::Layout | DirtyBit::LayoutDesc);
        }

        static std::uint32_t countInFlow(
            const Document& inDocument, const Frame& inFrame, NodeId inId
        )
        {
            std::uint32_t count = 0;
            inFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    if (!inFrame.alive(child) || inFrame.visible[child] == 0 ||
                        inFrame.style[child].display == Display::None)
                    {
                        return;
                    }

                    if (isOutOfFlow(inFrame, child))
                    {
                        return;
                    }

                    if (inDocument.kind[child] == Kind::Pool ||
                        inFrame.style[child].display == Display::Contents)
                    {
                        count += countInFlow(inDocument, inFrame, child);
                        return;
                    }

                    count++;
                }
            );

            return count;
        }

        void layout(
            Document& outDocument, Frame& outFrame, NodeId inRoot, const Chicane::Box::FontFamily* inFont
        )
        {
            if (inRoot == InvalidNode || !outFrame.alive(inRoot))
            {
                return;
            }

            if ((outFrame.dirty[inRoot] & (DirtyBit::Layout | DirtyBit::LayoutDesc)) == 0)
            {
                return;
            }

            const bool bRootLayout = (outFrame.dirty[inRoot] & DirtyBit::Layout) != 0;
            const bool bFlowDirty  = hasInFlowLayout(outFrame, inRoot, true);
            if (bRootLayout || (bFlowDirty && countInFlow(outDocument, outFrame, inRoot) > 1))
            {
                layoutNode(
                    outDocument,
                    outFrame,
                    inRoot,
                    0.0f,
                    0.0f,
                    outFrame.viewport.x,
                    outFrame.viewport.y,
                    true,
                    true,
                    inFont
                );
                clearLayout(outFrame, inRoot);
                return;
            }

            if (bFlowDirty)
            {
                const Box inner = paddingBox(outFrame, inRoot);
                outFrame.eachChild(
                    inRoot,
                    [&](NodeId child)
                    {
                        if (!outFrame.alive(child) || isOutOfFlow(outFrame, child) ||
                            outFrame.visible[child] == 0)
                        {
                            return;
                        }

                        if ((outFrame.dirty[child] & (DirtyBit::Layout | DirtyBit::LayoutDesc)) == 0)
                        {
                            return;
                        }

                        if ((outFrame.dirty[child] & DirtyBit::Layout) == 0 &&
                            !hasInFlowLayout(outFrame, child, true))
                        {
                            return;
                        }

                        layoutNode(
                            outDocument,
                            outFrame,
                            child,
                            outFrame.box[child].x,
                            outFrame.box[child].y,
                            inner.w,
                            inner.h,
                            true,
                            true,
                            inFont
                        );
                        clearLayout(outFrame, child);
                    }
                );
            }

            patchAbsolute(outDocument, outFrame, inRoot, inFont);
        }
    }
}
