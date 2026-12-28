#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Frame.hpp"

namespace Chicane
{
    namespace Grid
    {
        CHICANE_GRID String
        resolve(const Document& inDocument, const Frame& inFrame, NodeId inId, const String& inSource);
        CHICANE_GRID void bind(Document& outDocument, Frame& outFrame, NodeId inRoot);
    }
}
