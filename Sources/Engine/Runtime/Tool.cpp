#include "Chicane/Runtime/Tool.hpp"

#include "Chicane/Runtime/Instance.hpp"
#include "Chicane/Runtime/Instance/CreateInfo.hpp"

namespace Chicane
{
    Tool::~Tool()
    {
        close();
    }

    void Tool::attach(Instance& inInstance)
    {
        m_host = &inInstance;
        ((inInstance.getScene() != nullptr) ? (m_flags |= ToolFlags::Guest) : (m_flags &= ~ToolFlags::Guest));

        onAttach(inInstance);
    }

    void Tool::detach(Instance& inInstance)
    {
        onDetach(inInstance);
        close();
    }

    bool Tool::hasInstance() const
    {
        return m_instance != nullptr;
    }

    Instance& Tool::getInstance()
    {
        return *m_instance;
    }

    const Instance& Tool::getInstance() const
    {
        return *m_instance;
    }

    Instance& Tool::getHost()
    {
        if (m_instance)
        {
            return m_instance->getHost();
        }

        return *m_host;
    }

    const Instance& Tool::getHost() const
    {
        if (m_instance)
        {
            return m_instance->getHost();
        }

        return *m_host;
    }

    bool Tool::isGuest() const
    {
        return has(m_flags, ToolFlags::Guest);
    }

    void Tool::bind(Instance& inInstance)
    {
        m_instance = &inInstance;
    }

    Instance& Tool::open(const InstanceCreateInfo& inCreateInfo)
    {
        m_owned = m_host->spawn(inCreateInfo);

        if (!m_instance)
        {
            m_instance = m_owned.get();
        }

        return *m_instance;
    }

    void Tool::close()
    {
        if (m_owned)
        {
            m_owned->stop();
            m_owned.reset();
        }

        m_instance = nullptr;
        m_host     = nullptr;
        m_flags &= ~ToolFlags::Guest;
    }
}
