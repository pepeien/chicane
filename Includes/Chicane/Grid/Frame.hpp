#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Box.hpp"
#include "Chicane/Grid/Dirty.hpp"
#include "Chicane/Grid/Display.hpp"
#include "Chicane/Grid/Motion.hpp"
#include "Chicane/Grid/Node.hpp"
#include "Chicane/Grid/Style/Computed.hpp"

namespace Chicane
{
    namespace Grid
    {
        class CHICANE_GRID Frame
        {
        public:
            Frame();

        public:
            void reset();
            NodeId alloc();
            void destroyTree(NodeId inId);
            void unlink(NodeId inId);
            void append(NodeId inParent, NodeId inChild);

            void mark(NodeId inId, Dirty inBits);
            void clear(NodeId inId, Dirty inBits);
            void retireDisplay(NodeId inId);

            std::uint32_t size() const;

            bool alive(NodeId inId) const;

            template <typename Fn>
            void eachChild(NodeId inId, Fn&& inFn) const
            {
                for (NodeId child = firstChild[inId]; child != InvalidNode; child = nextSibling[child])
                {
                    inFn(child);
                }
            }

        public:
            Vec2                       viewport;

            std::vector<NodeId>        parent;
            std::vector<NodeId>        firstChild;
            std::vector<NodeId>        lastChild;
            std::vector<NodeId>        nextSibling;
            std::vector<NodeId>        prevSibling;

            std::vector<Dirty>         dirty;
            std::vector<std::uint32_t> generation;
            std::vector<std::uint8_t>  visible;
            std::vector<std::uint8_t>  recycled;

            std::vector<Computed>      style;
            std::vector<Motion>        motion;

            NodeId                     hovered = InvalidNode;

            std::vector<Box>           box;
            std::vector<Box>           clip;
            std::vector<std::uint32_t> quadIndex;
            std::vector<std::uint32_t> glyphIndex;

            DisplayList                display;
            bool                       bDisplayMutated = false;

        private:
            void grow(std::uint32_t inSize);
            void recycle(NodeId inId);

        private:
            std::vector<NodeId> m_free;
        };
    }
}
