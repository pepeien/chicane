#include "Chicane/Runtime/Scene/Director.reflected.hpp"

#include "Chicane/Core/Reflection/Type/Registry.hpp"

#include "Chicane/Runtime/Instance.hpp"
#include "Chicane/Runtime/Instance/Transport.hpp"
#include "Chicane/Runtime/Scene.hpp"

namespace Chicane
{
    Director::Director()
        : m_scene(nullptr),
          m_session(DirectorSession::Stopped)
    {}

    Director::~Director() = default;

    Scene* Director::getScene() const
    {
        return m_scene;
    }

    void Director::setScene(Scene* inScene)
    {
        m_scene = inScene;

        onAttached();
    }

    void Director::onAttached()
    {}

    void Director::play()
    {
        if (!m_scene)
        {
            return;
        }

        if (!m_scene->ownsObjects())
        {
            m_scene->runOnOwner([this]() { play(); });

            return;
        }

        if (isPlaying())
        {
            return;
        }

        commitPlay();
    }

    void Director::pause()
    {
        if (!m_scene)
        {
            return;
        }

        if (!m_scene->ownsObjects())
        {
            m_scene->runOnOwner([this]() { pause(); });

            return;
        }

        commitPause();
    }

    void Director::stop()
    {
        if (!m_scene)
        {
            return;
        }

        if (!m_scene->ownsObjects())
        {
            m_scene->runOnOwner([this]() { stop(); });

            return;
        }

        commitStop();
    }

    bool Director::isPlaying() const
    {
        return m_session.load(std::memory_order_relaxed) == DirectorSession::Playing;
    }

    bool Director::isPaused() const
    {
        return m_session.load(std::memory_order_relaxed) == DirectorSession::Paused;
    }

    String Director::typeName() const
    {
        const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(typeid(*this));
        if (!type)
        {
            return "Director";
        }

        for (const String& name : type->getNames())
        {
            if (!name.contains("::"))
            {
                return name;
            }
        }

        return type->getName();
    }

    void Director::commitPlay()
    {
        if (m_scene)
        {
            if (Instance* instance = m_scene->getInstance())
            {
                instance->transport(TransportState::Play, TransportSystem::All);
            }
        }

        m_session.store(DirectorSession::Playing, std::memory_order_relaxed);
    }

    void Director::commitPause()
    {
        if (!isPlaying())
        {
            return;
        }

        if (m_scene)
        {
            if (Instance* instance = m_scene->getInstance())
            {
                instance->transport(TransportState::Pause, TransportSystem::All);
            }
        }

        m_session.store(DirectorSession::Paused, std::memory_order_relaxed);
    }

    void Director::commitStop()
    {
        m_session.store(DirectorSession::Stopped, std::memory_order_relaxed);

        if (!m_scene)
        {
            return;
        }

        if (Instance* instance = m_scene->getInstance())
        {
            instance->transport(TransportState::Stop, TransportSystem::All);
        }
    }
}
