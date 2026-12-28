#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/NodeId.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Document;

        using Factory = void (*)(Document&, NodeId);
    }
}
