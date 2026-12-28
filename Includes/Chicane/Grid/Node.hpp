#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Kind.hpp"
#include "Chicane/Grid/NodeId.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Document;

        class CHICANE_GRID Node
        {
        public:
            Node();
            Node(Document* inDocument, NodeId inId);

        public:
            bool valid() const;
            NodeId id() const;

            Kind kind() const;
            String tag() const;
            String elementId() const;
            String className() const;

        private:
            Document* m_document;
            NodeId    m_id;
        };
    }
}
