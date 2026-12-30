#include "Chicane/Runtime/Scene/Director.reflected.hpp"

#include <cstring>

#include "Chicane/Core/Reflection/Type/Registry.hpp"

#include "Chicane/Grid/View.hpp"
#include "Chicane/Runtime/Controller.hpp"
#include "Chicane/Runtime/Instance.hpp"
#include "Chicane/Runtime/Instance/Transport.hpp"
#include "Chicane/Runtime/Scene.hpp"

namespace Chicane
{
    Director::Director()
        : m_scene(nullptr),
          m_controllerId(String::sEmpty())
    {}

    Director::Director(const Director& inOther)
        : m_scene(inOther.m_scene),
          m_controllerId(inOther.m_controllerId)
    {}

    Director& Director::operator=(const Director& inOther)
    {
        if (this == &inOther)
        {
            return *this;
        }

        clearControllers();

        m_scene        = inOther.m_scene;
        m_controllerId = inOther.m_controllerId;

        return *this;
    }

    Director::~Director()
    {
        clearControllers();
    }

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

    void Director::onSessionPresented()
    {}

    void Director::load()
    {
        if (!m_scene)
        {
            return;
        }

        Instance* instance = m_scene->getInstance();
        Window*   window   = instance ? instance->getWindow() : nullptr;

        if (window && !controllerFor(window) && getController("Player") == nullptr)
        {
            if (Controller* controller = createController("Player"))
            {
                controller->bindWindow(window);

                m_controllerId = "Player";
            }
        }

        play();
    }

    void Director::unload()
    {
        if (m_scene && (isPlaying() || isPaused()))
        {
            endSession();
        }

        releaseController();
    }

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

    String Director::sessionView() const
    {
        return String::sEmpty();
    }

    void Director::endSession()
    {
        if (!m_scene)
        {
            return;
        }

        if (!m_scene->ownsObjects())
        {
            m_scene->runOnOwner([this]() { endSession(); });

            return;
        }

        if (!isPlaying() && !isPaused())
        {
            return;
        }

        onPlayEnded();

        if (Instance* instance = m_scene->getInstance())
        {
            instance->transport(TransportState::Pause, TransportSystem::Physics);
            instance->transport(TransportState::Pause, TransportSystem::Animation);
            instance->transport(TransportState::Pause, TransportSystem::Audio);
        }
    }

    void Director::onPlayEnded()
    {}

    bool Director::isPlaying() const
    {
        const Instance* instance = m_scene ? m_scene->getInstance() : nullptr;

        if (!instance)
        {
            return false;
        }

        return instance->isState(InstanceSystem::Scene, InstanceState::Playing) &&
               instance->isState(InstanceSystem::Physics, InstanceState::Playing);
    }

    bool Director::isPaused() const
    {
        const Instance* instance = m_scene ? m_scene->getInstance() : nullptr;

        if (!instance)
        {
            return false;
        }

        return instance->isState(InstanceSystem::Scene, InstanceState::Paused);
    }

    Controller* Director::createController(const String& inId)
    {
        if (inId.isEmpty())
        {
            return nullptr;
        }

        const auto found = m_controllers.find(inId);

        if (found != m_controllers.end())
        {
            return found->second.get();
        }

        std::unique_ptr<Controller> controller = std::make_unique<Controller>();

        if (m_scene)
        {
            if (Instance* instance = m_scene->getInstance())
            {
                controller->bindWindow(instance->getWindow());
            }
        }

        Controller* result = controller.get();

        m_controllers.emplace(inId, std::move(controller));

        return result;
    }

    Controller* Director::getController(const String& inId) const
    {
        const auto found = m_controllers.find(inId);

        if (found == m_controllers.end())
        {
            return nullptr;
        }

        return found->second.get();
    }

    Controller* Director::controllerFor(const Window* inWindow) const
    {
        if (!inWindow)
        {
            return nullptr;
        }

        for (const auto& [id, controller] : m_controllers)
        {
            if (controller && controller->getWindow() == inWindow)
            {
                return controller.get();
            }
        }

        return nullptr;
    }

    void Director::deleteController(const String& inId)
    {
        const auto found = m_controllers.find(inId);

        if (found == m_controllers.end())
        {
            return;
        }

        Controller* controller = found->second.get();

        if (controller)
        {
            controller->deattach();
        }

        if (m_controllerId == inId)
        {
            m_controllerId = String::sEmpty();
        }

        m_controllers.erase(found);
    }

    String Director::typeName() const
    {
        ReflectionTypeRegistry&   registry = ReflectionTypeRegistry::sInstance();
        const std::type_info&     info     = typeid(*this);
        const ReflectionTypeInfo* type     = registry.find(info);

        if (!type)
        {
            for (const auto& [name, candidate] : registry.getAll())
            {
                if (!candidate.typeIndex.has_value())
                {
                    continue;
                }

                if (std::strcmp(candidate.typeIndex->name(), info.name()) != 0)
                {
                    continue;
                }

                type = &candidate;

                break;
            }
        }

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

    std::unique_ptr<Grid::View> Director::createSessionView(Box::Engine*)
    {
        return nullptr;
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
                instance->transport(
                    TransportState::Pause,
                    TransportSystem::Scene | TransportSystem::Physics | TransportSystem::Animation |
                        TransportSystem::Audio
                );
            }
        }
    }

    void Director::commitStop()
    {
        if (!m_scene)
        {
            return;
        }

        if (Instance* instance = m_scene->getInstance())
        {
            instance->transport(TransportState::Stop, TransportSystem::All);
        }
    }

    void Director::releaseController()
    {
        if (m_controllerId.isEmpty() || !m_scene)
        {
            m_controllerId = String::sEmpty();

            return;
        }

        const String id = m_controllerId;
        m_controllerId  = String::sEmpty();

        deleteController(id);
    }

    void Director::clearControllers()
    {
        for (auto& [id, controller] : m_controllers)
        {
            if (controller)
            {
                controller->deattach();
            }
        }

        m_controllers.clear();

        m_controllerId = String::sEmpty();
    }

    DirectorControllerMap Director::detachControllers(String& outOwnedId)
    {
        outOwnedId     = m_controllerId;
        m_controllerId = String::sEmpty();

        DirectorControllerMap controllers = std::move(m_controllers);

        m_controllers.clear();

        return controllers;
    }

    void Director::attachControllers(DirectorControllerMap inControllers, const String& inOwnedId)
    {
        m_controllers  = std::move(inControllers);
        m_controllerId = inOwnedId;
    }
}
