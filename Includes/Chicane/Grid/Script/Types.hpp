#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/NodeId.hpp"

struct lua_State;

namespace Chicane
{
    namespace Grid
    {
        class View;

        namespace Types
        {
            CHICANE_GRID void pushComponent(lua_State* inState, Component* inComponent);
            CHICANE_GRID bool isComponent(lua_State* inState, int inIndex);
            CHICANE_GRID Component* checkComponent(lua_State* inState, int inIndex);

            CHICANE_GRID void pushNode(lua_State* inState, View* inView, NodeId inId);
        }
    }
}
