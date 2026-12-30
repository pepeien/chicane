#pragma once

#include "Chicane/Core/Changeable.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/ClassList.hpp"
#include "Chicane/Grid/NodeId.hpp"

namespace Chicane
{
    namespace Grid
    {
        class View;

        CH_TYPE(Manual)
        class CHICANE_GRID ScriptNode
        {
        public:
            ScriptNode();

            ~ScriptNode();

            ScriptNode(const ScriptNode&)            = delete;
            ScriptNode& operator=(const ScriptNode&) = delete;

        public:
            void bind(View* inView, NodeId inId);
            void sync();

            CH_FUNCTION()
            String getText() const;

            CH_FUNCTION()
            void setText(const String& inValue);

        public:
            CH_FIELD()
            ClassList classList;

        private:
            void onClassListChanged();

        private:
            View*                           m_view;
            NodeId                          m_id;
            bool                            m_bSyncing;
            Changeable::ChangesSubscription m_classSubscription;
        };
    }
}
