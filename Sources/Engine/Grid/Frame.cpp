#include "Chicane/Grid/Frame.hpp"

#include <algorithm>

namespace Chicane
{
    namespace Grid
    {
        Frame::Frame()
        {
            reset();
        }

        void Frame::reset()
        {
            viewport = Vec2();
            parent.clear();
            firstChild.clear();
            lastChild.clear();
            nextSibling.clear();
            prevSibling.clear();
            dirty.clear();
            generation.clear();
            visible.clear();
            recycled.clear();
            style.clear();
            motion.clear();
            hovered         = InvalidNode;
            box.clear();
            clip.clear();
            quadIndex.clear();
            glyphIndex.clear();
            display.clear();
            bDisplayMutated = false;
            m_free.clear();
            grow(1);
        }

        void Frame::grow(std::uint32_t inSize)
        {
            parent.resize(inSize, InvalidNode);
            firstChild.resize(inSize, InvalidNode);
            lastChild.resize(inSize, InvalidNode);
            nextSibling.resize(inSize, InvalidNode);
            prevSibling.resize(inSize, InvalidNode);
            dirty.resize(inSize, 0);
            generation.resize(inSize, 0);
            visible.resize(inSize, 1);
            recycled.resize(inSize, 0);
            style.resize(inSize);
            motion.resize(inSize);
            box.resize(inSize);
            clip.resize(inSize);
            quadIndex.resize(inSize, NoSlot);
            glyphIndex.resize(inSize, NoSlot);
        }

        NodeId Frame::alloc()
        {
            if (!m_free.empty())
            {
                const NodeId id = m_free.back();
                m_free.pop_back();
                recycled[id]     = 0;
                parent[id]       = InvalidNode;
                firstChild[id]   = InvalidNode;
                lastChild[id]    = InvalidNode;
                nextSibling[id]  = InvalidNode;
                prevSibling[id]  = InvalidNode;
                dirty[id]        = 0;
                visible[id]      = 1;
                style[id]        = Computed();
                motion[id]       = Motion();
                box[id]          = Box();
                clip[id]         = Box();
                quadIndex[id]    = NoSlot;
                glyphIndex[id]   = NoSlot;
                generation[id]  += 1;

                return id;
            }

            const NodeId id = static_cast<NodeId>(parent.size());
            grow(id + 1);

            return id;
        }

        void Frame::unlink(NodeId inId)
        {
            if (inId == InvalidNode)
            {
                return;
            }

            const NodeId owner = parent[inId];
            if (owner != InvalidNode)
            {
                if (prevSibling[inId] != InvalidNode)
                {
                    nextSibling[prevSibling[inId]] = nextSibling[inId];
                }
                else
                {
                    firstChild[owner] = nextSibling[inId];
                }

                if (nextSibling[inId] != InvalidNode)
                {
                    prevSibling[nextSibling[inId]] = prevSibling[inId];
                }
                else
                {
                    lastChild[owner] = prevSibling[inId];
                }
            }

            parent[inId]      = InvalidNode;
            nextSibling[inId] = InvalidNode;
            prevSibling[inId] = InvalidNode;
        }

        void Frame::recycle(NodeId inId)
        {
            retireDisplay(inId);
            firstChild[inId]  = InvalidNode;
            lastChild[inId]   = InvalidNode;
            dirty[inId]       = 0;
            visible[inId]     = 1;
            style[inId]       = Computed();
            motion[inId]      = Motion();
            box[inId]         = Box();
            clip[inId]        = Box();
            generation[inId] += 1;
            recycled[inId]    = 1;
            m_free.push_back(inId);
        }

        void Frame::retireDisplay(NodeId inId)
        {
            if (inId == InvalidNode || inId >= quadIndex.size())
            {
                return;
            }

            bool bChanged = false;
            if (quadIndex[inId] != NoSlot && quadIndex[inId] < display.quads.size())
            {
                display.quads[quadIndex[inId]] = Quad();
                quadIndex[inId]                = NoSlot;
                bChanged                       = true;
            }

            if (glyphIndex[inId] != NoSlot && glyphIndex[inId] < display.glyphs.size())
            {
                display.glyphs[glyphIndex[inId]] = GlyphDraw();
                glyphIndex[inId]                 = NoSlot;
                bChanged                         = true;
            }

            const auto previous = display.items.size();
            display.items.erase(
                std::remove_if(
                    display.items.begin(),
                    display.items.end(),
                    [inId](const DrawItem& inItem)
                    {
                        return inItem.node == inId;
                    }
                ),
                display.items.end()
            );
            if (display.items.size() != previous)
            {
                bChanged = true;
            }

            if (bChanged)
            {
                bDisplayMutated = true;
            }
        }

        void Frame::destroyTree(NodeId inId)
        {
            if (inId == InvalidNode || inId >= parent.size() || recycled[inId])
            {
                return;
            }

            NodeId child = firstChild[inId];
            while (child != InvalidNode)
            {
                const NodeId next = nextSibling[child];
                destroyTree(child);
                child = next;
            }

            unlink(inId);
            recycle(inId);
        }

        void Frame::append(NodeId inParent, NodeId inChild)
        {
            parent[inChild]      = inParent;
            prevSibling[inChild] = lastChild[inParent];
            nextSibling[inChild] = InvalidNode;

            if (lastChild[inParent] != InvalidNode)
            {
                nextSibling[lastChild[inParent]] = inChild;
            }
            else
            {
                firstChild[inParent] = inChild;
            }

            lastChild[inParent] = inChild;
        }

        void Frame::mark(NodeId inId, Dirty inBits)
        {
            if (inId == InvalidNode || inId >= dirty.size())
            {
                return;
            }

            dirty[inId] |= inBits;

            Dirty descendant = 0;
            if (inBits & DirtyBit::Bind)
            {
                descendant |= DirtyBit::BindDesc;
            }
            if (inBits & DirtyBit::Style)
            {
                descendant |= DirtyBit::StyleDesc;
            }
            if (inBits & DirtyBit::Layout)
            {
                descendant |= DirtyBit::LayoutDesc;
            }
            if (inBits & DirtyBit::Paint)
            {
                descendant |= DirtyBit::PaintDesc;
            }

            if (descendant == 0)
            {
                return;
            }

            for (NodeId owner = parent[inId]; owner != InvalidNode; owner = parent[owner])
            {
                dirty[owner] |= descendant;
            }
        }

        void Frame::clear(NodeId inId, Dirty inBits)
        {
            if (inId == InvalidNode || inId >= dirty.size())
            {
                return;
            }

            dirty[inId] = static_cast<Dirty>(dirty[inId] & ~inBits);
        }

        std::uint32_t Frame::size() const
        {
            return static_cast<std::uint32_t>(parent.size());
        }

        bool Frame::alive(NodeId inId) const
        {
            return inId != InvalidNode && inId < recycled.size() && recycled[inId] == 0;
        }
    }
}
