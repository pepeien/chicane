#include "Chicane/Grid/Script/Node.reflected.hpp"

#include "Chicane/Core/Log.hpp"
#include "Chicane/Grid/View.hpp"

namespace Chicane
{
    namespace Grid
    {
        ScriptNode::ScriptNode()
            : classList(),
              m_view(nullptr),
              m_id(InvalidNode),
              m_bSyncing(false),
              m_classSubscription()
        {
            m_classSubscription = classList.watchChanges([this]() { onClassListChanged(); });
        }

        ScriptNode::~ScriptNode()
        {
            m_classSubscription.complete();
        }

        void ScriptNode::bind(View* inView, NodeId inId)
        {
            m_view = inView;
            m_id   = inId;

            sync();
        }

        void ScriptNode::sync()
        {
            if (!m_view || m_id == InvalidNode || m_id >= m_view->document().className.size())
            {
                return;
            }

            const ClassList next(m_view->document().className[m_id]);

            if (classList == next)
            {
                return;
            }

            m_bSyncing = true;
            classList  = next;
            m_bSyncing = false;
        }

        String ScriptNode::getText() const
        {
            if (!m_view || m_id == InvalidNode || m_id >= m_view->document().boundText.size())
            {
                return String::sEmpty();
            }

            return m_view->document().boundText[m_id];
        }

        void ScriptNode::setText(const String& inValue)
        {
            if (!m_view)
            {
                return;
            }

            m_view->setNodeText(m_id, inValue);
        }

        void ScriptNode::onClassListChanged()
        {
            if (m_bSyncing || !m_view)
            {
                Log::info("classList change skipped syncing %d view %d", m_bSyncing ? 1 : 0, m_view ? 1 : 0);

                return;
            }

            Log::info("classList node %u -> '%s'", static_cast<unsigned>(m_id), classList.toString().toChar());
            m_view->setNodeClassValue(m_id, classList.toString());
        }
    }
}
