#pragma once

#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Frame.hpp"
#include "Chicane/Grid/Node.hpp"
#include "Chicane/Grid/Style/Computed.hpp"
#include "Chicane/Grid/Template.hpp"

namespace Chicane
{
    namespace Grid
    {
        CHICANE_GRID Template compileTemplate(const XmlNode& inNode);
        CHICANE_GRID NodeId instantiate(
            Document&      outDocument,
            Frame&         outFrame,
            const Template& inTemplate,
            NodeId         inParent,
            bool           bInstance
        );
        CHICANE_GRID NodeId compile(Document& outDocument, Frame& outFrame, const XmlNode& inRoot);
        CHICANE_GRID void graftIcon(Document& outDocument, Frame& outFrame, NodeId inId);
        CHICANE_GRID void seedWindowLocals(Document& outDocument, NodeId inId);
    }
}
