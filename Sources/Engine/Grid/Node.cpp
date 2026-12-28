#include "Chicane/Grid/Node.hpp"

#include "Chicane/Grid/Document.hpp"

namespace Chicane
{
    namespace Grid
    {
        Node::Node()
            : m_document(nullptr),
              m_id(InvalidNode)
        {
        }

        Node::Node(Document* inDocument, NodeId inId)
            : m_document(inDocument),
              m_id(inId)
        {
        }

        bool Node::valid() const
        {
            return m_document != nullptr && m_id != InvalidNode;
        }

        NodeId Node::id() const
        {
            return m_id;
        }

        Kind Node::kind() const
        {
            if (!valid() || m_id >= m_document->kind.size())
            {
                return Kind::Element;
            }

            return m_document->kind[m_id];
        }

        String Node::tag() const
        {
            if (!valid() || m_id >= m_document->tag.size())
            {
                return String();
            }

            return m_document->tag[m_id];
        }

        String Node::elementId() const
        {
            if (!valid() || m_id >= m_document->elementId.size())
            {
                return String();
            }

            return m_document->elementId[m_id];
        }

        String Node::className() const
        {
            if (!valid() || m_id >= m_document->className.size())
            {
                return String();
            }

            return m_document->className[m_id];
        }
    }
}
