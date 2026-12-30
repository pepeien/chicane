#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Instance.hpp"

#include <stdexcept>
#include <typeindex>
#include <typeinfo>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/Script/Channel.hpp"
#include "Chicane/Core/Worker/Pool.hpp"

#include "Chicane/Runtime/Controller.hpp"
#include "Chicane/Runtime/Scene/Component/Mesh.hpp"
#include "Chicane/Runtime/Scene/Component/Physics.hpp"
#include "Chicane/Runtime/Scene/Event/Sink.hpp"
#include "Chicane/Runtime/Scene/Script.hpp"
#include "Chicane/Runtime/Track.hpp"

namespace Chicane
{
    static void evaluateMeshPoses(Scene& inScene)
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Mesh", "Poses");

        std::vector<CMesh*> meshes;

        for (CMesh* mesh : inScene.getComponents<CMesh>())
        {
            if (mesh && mesh->hasSkeleton())
            {
                meshes.push_back(mesh);
            }
        }

        WorkerPool::sParallel(meshes.size(), [&meshes](std::size_t index) { meshes.at(index)->evaluatePose(); });
    }

    Instance* Scene::getInstance() const
    {
        return m_runtime.instance;
    }

    void Scene::setInstance(Instance* inInstance)
    {
        m_runtime.instance = inInstance;
    }

    void Scene::setDirector(const String& inTypeName)
    {
        if (!ownsObjects())
        {
            runOnOwner([this, inTypeName]() { setDirector(inTypeName); });

            return;
        }

        const ReflectionTypeInfo* type = Track::findType(inTypeName);

        if (!type)
        {
            Log::error("Track director [" + inTypeName + "] is not registered");

            return;
        }

        const bool bSameType = m_runtime.director && type->typeIndex.has_value() &&
                               std::type_index(typeid(*m_runtime.director)) == type->typeIndex.value();

        if (bSameType)
        {
            return;
        }

        std::map<String, std::unique_ptr<Controller>> controllers;
        String                                        ownedId;

        if (m_runtime.director)
        {
            controllers = m_runtime.director->detachControllers(ownedId);

            m_runtime.director->unload();
        }

        m_runtime.director.reset(type->create<Director>());

        if (!m_runtime.director)
        {
            return;
        }

        m_runtime.director->attachControllers(std::move(controllers), ownedId);
        m_runtime.director->setScene(this);
    }

    void Scene::syncTrackDirector()
    {
        if (!ownsObjects())
        {
            runOnOwner([this]() { syncTrackDirector(); });

            return;
        }

        if (m_runtime.filepath.isEmpty() || !FileSystem::exists(m_runtime.filepath))
        {
            return;
        }

        const XmlDocument document = Xml::load(m_runtime.filepath);
        const XmlNode     root     = document.getFirstChild();

        if (root.empty())
        {
            return;
        }

        const String director = root.getAttribute("director");

        if (director.isEmpty())
        {
            return;
        }

        setDirector(director);
    }

    Director* Scene::getDirector() const
    {
        return m_runtime.director.get();
    }

    Scene::Scene()
        : m_flags(SceneFlags::None)
    {
        m_events.sink = std::make_shared<SceneEventSink>();
    }

    Scene::~Scene()
    {
        if (m_runtime.director)
        {
            m_runtime.director->unload();
        }

        m_runtime.director.reset();

        if (m_events.sink)
        {
            m_events.sink->bIsOpen.store(false, std::memory_order_release);
        }

        claim();
        drainMutations();

        deleteComponents();
        deleteActors();
    }

    bool Scene::isLoaded() const
    {
        return has(m_flags, SceneFlags::Loaded);
    }

    void Scene::load()
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Load", "Scene");

        claim();

        if (!m_runtime.director)
        {
            m_runtime.director = std::make_unique<Director>();

            m_runtime.director->setScene(this);
        }

        onLoad();

        const std::vector<Actor*> actors = getActors();

        for (Actor* actor : actors)
        {
            loadObject(actor);
        }

        const std::vector<Component*> components = getComponents();

        for (Component* component : components)
        {
            loadObject(component);
        }

        m_flags |= SceneFlags::Loaded;

        drainMutations();
    }

    void Scene::unload()
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Unload", "Scene");

        if (m_runtime.director)
        {
            m_runtime.director->unload();
        }

        m_flags &= ~SceneFlags::Loaded;

        for (auto& [type, components] : m_components.items)
        {
            for (Component* component : components)
            {
                component->onUnload();
            }
        }

        for (auto& [type, actors] : m_actors.items)
        {
            for (Actor* actor : actors)
            {
                actor->onUnload();
            }
        }

        onUnload();

        m_runtime.script.reset();
    }

    void Scene::tick(float inDeltaTime)
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Tick", "Scene");

        claim();
        drainMutations();

        pumpEvents();

        if (isSimulationPaused())
        {
            return;
        }

        if (m_runtime.script)
        {
            CH_TRACER_SCOPE_SLICE("Scene", "Tick", "Script");

            m_runtime.script->tick(inDeltaTime);
        }

        tickActors(inDeltaTime);
        tickComponents(inDeltaTime);
        evaluateMeshPoses(*this);

        flushSpatial();

        onTick(inDeltaTime);
    }

    void Scene::claim()
    {
        m_runtime.owner.store(std::this_thread::get_id(), std::memory_order_release);
    }

    bool Scene::ownsObjects() const
    {
        const std::thread::id owner = m_runtime.owner.load(std::memory_order_acquire);

        return owner == std::thread::id() || owner == std::this_thread::get_id();
    }

    void Scene::runOnOwner(std::function<void()> inWork)
    {
        if (!inWork)
        {
            return;
        }

        if (ownsObjects())
        {
            inWork();

            return;
        }

        m_runtime.mutations.push(std::move(inWork));
    }

    void Scene::drainMutations()
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Mutations", "Drain");

        std::vector<std::function<void()>> mutations = m_runtime.mutations.drain();

        for (std::function<void()>& mutation : mutations)
        {
            mutation();
        }
    }

    void Scene::open(const FileSystem::Path& inFilepath)
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Open", "Scene");

        m_runtime.script.reset();

        Track::open(*this, inFilepath);

        loadSceneScript(inFilepath);
    }

    std::uint64_t Scene::subscribe(const String& inName, std::function<void(const String&)> inCallback)
    {
        return m_runtime.bus.subscribe(inName, std::move(inCallback));
    }

    std::uint64_t Scene::subscribe(
        const String& inId, const String& inName, std::function<void(const String&)> inCallback
    )
    {
        return m_runtime.bus.subscribe(inId, inName, std::move(inCallback));
    }

    void Scene::unsubscribe(std::uint64_t inToken)
    {
        if (forgetLocalListener(inToken))
        {
            return;
        }

        m_runtime.bus.unsubscribe(inToken);
    }

    void Scene::send(const String& inName, const String& inData)
    {
        receive(inName, inData);

        if (Instance* instance = getInstance())
        {
            instance->publishToViews({inName, inData});
        }
    }

    void Scene::sendTo(const String& inId, const String& inName, const String& inData)
    {
        if (inId.isEmpty())
        {
            send(inName, inData);

            return;
        }

        receive(inId, inName, inData);

        if (Instance* instance = getInstance())
        {
            instance->publishToViews({inName, inData, inId});
        }
    }

    void Scene::enqueueFromView(const Script::Event& inEvent)
    {
        m_runtime.fromViews.push(inEvent);
    }

    void Scene::receive(const String& inName, const String& inData)
    {
        m_runtime.bus.send(inName, inData);
    }

    void Scene::receive(const String& inId, const String& inName, const String& inData)
    {
        m_runtime.bus.send(inId, inName, inData);
    }

    void Scene::pumpEvents()
    {
        for (const Script::Event& event : m_runtime.fromViews.drain())
        {
            if (event.id.isEmpty())
            {
                receive(event.name, event.data);

                continue;
            }

            receive(event.id, event.name, event.data);
        }

        pumpLocalEvents();
    }

    void Scene::loadSceneScript(const FileSystem::Path& inTrack)
    {
        m_runtime.script.reset();

        if (inTrack.isEmpty())
        {
            return;
        }

        const FileSystem::Path script = inTrack.withExtension(SceneScript::EXTENSION);

        if (!FileSystem::exists(script))
        {
            return;
        }

        m_runtime.script = std::make_unique<SceneScript>(this);

        if (!m_runtime.script->load(script))
        {
            m_runtime.script.reset();
        }
    }

    void Scene::save(const FileSystem::Path& inFilepath) const
    {
        Track::save(*this, inFilepath);
    }

    void Scene::save() const
    {
        Track::save(*this, m_runtime.filepath);
    }

    XmlDocument Scene::capture() const
    {
        if (!ownsObjects())
        {
            throw std::runtime_error("Scene capture must run on the owner thread");
        }

        return Track::capture(*this);
    }

    void Scene::restore(const XmlDocument& inDocument)
    {
        if (!ownsObjects())
        {
            throw std::runtime_error("Scene restore must run on the owner thread");
        }

        Track::restore(*this, inDocument);
    }

    const FileSystem::Path& Scene::getFilepath() const
    {
        return m_runtime.filepath;
    }

    void Scene::setFilepath(const FileSystem::Path& inFilepath)
    {
        m_runtime.filepath = inFilepath;
    }

    void Scene::loadObject(Object* inObject)
    {
        if (!inObject || has(inObject->m_flags, ObjectFlags::HasLoaded))
        {
            return;
        }

        inObject->m_flags |= ObjectFlags::HasLoaded;

        inObject->onLoad();
    }

    void Scene::beginDeferredLoad()
    {
        m_runtime.deferredLoads++;
    }

    void Scene::endDeferredLoad()
    {
        if (m_runtime.deferredLoads == 0)
        {
            return;
        }

        m_runtime.deferredLoads--;

        if (m_runtime.deferredLoads > 0 || !isLoaded())
        {
            return;
        }

        const std::vector<Actor*> actors = getActors();

        for (Actor* actor : actors)
        {
            loadObject(actor);
        }

        const std::vector<Component*> components = getComponents();

        for (Component* component : components)
        {
            loadObject(component);
        }
    }

    void Scene::clearSerializable()
    {
        if (!ownsObjects())
        {
            runOnOwner([this]() { clearSerializable(); });

            return;
        }

        std::vector<Component*> components = getComponents();

        for (Component* component : components)
        {
            if (!component || component->getOrigin() == ObjectOrigin::Transient)
            {
                continue;
            }

            bool bKeep = false;

            for (Object* parent = component->getParent(); parent; parent = parent->getParent())
            {
                if (parent->getOrigin() == ObjectOrigin::Transient)
                {
                    bKeep = true;

                    break;
                }
            }

            if (bKeep)
            {
                continue;
            }

            component->detach();
            removeComponent(component);

            delete component;
        }

        std::vector<Actor*> actors = getActors();

        for (Actor* actor : actors)
        {
            if (!actor || actor->getOrigin() == ObjectOrigin::Transient)
            {
                continue;
            }

            removeActor(actor);

            delete actor;
        }
    }

    Actor* Scene::createActorFromTag(const String& inTypeName)
    {
        const ReflectionTypeInfo* type = Track::findType(inTypeName);

        if (!type)
        {
            throw std::runtime_error("Unknown actor type [" + inTypeName.toStandard() + "]");
        }

        auto construct = [type, inTypeName]() -> Actor*
        {
            Object* instance = type->create<Object>({});
            Actor*  actor    = dynamic_cast<Actor*>(instance);

            if (!actor)
            {
                delete instance;

                throw std::runtime_error("Reflected type [" + inTypeName.toStandard() + "] is not an actor");
            }

            return actor;
        };

        return adoptActor(construct());
    }

    Component* Scene::createComponentFromTag(const String& inTypeName)
    {
        const ReflectionTypeInfo* type = Track::findType(inTypeName);

        if (!type)
        {
            throw std::runtime_error("Unknown component type [" + inTypeName.toStandard() + "]");
        }

        auto construct = [type, inTypeName]() -> Component*
        {
            Object*    instance  = type->create<Object>({});
            Component* component = dynamic_cast<Component*>(instance);

            if (!component)
            {
                delete instance;

                throw std::runtime_error("Reflected type [" + inTypeName.toStandard() + "] is not a component");
            }

            return component;
        };

        return adoptComponent(construct());
    }

    Actor* Scene::adoptActor(Actor* inActor)
    {
        if (!inActor)
        {
            return nullptr;
        }

        if (!ownsObjects())
        {
            runOnOwner([this, inActor]() { adoptActor(inActor); });

            return inActor;
        }

        std::unordered_map<std::type_index, std::vector<Actor*>>::mapped_type& typed =
            m_actors.items[std::type_index(typeid(*inActor))];

        typed.push_back(inActor);

        m_actors.count++;

        attachObject(inActor, Actor::TAG_ID);

        if (isLoaded() && m_runtime.deferredLoads == 0)
        {
            loadObject(inActor);
        }

        if (!m_actors.observable.isEmpty())
        {
            m_actors.observable.next(getActors());
        }

        return inActor;
    }

    Component* Scene::adoptComponent(Component* inComponent)
    {
        if (!inComponent)
        {
            return nullptr;
        }

        if (!ownsObjects())
        {
            runOnOwner([this, inComponent]() { adoptComponent(inComponent); });

            return inComponent;
        }

        std::unordered_map<std::type_index, std::vector<Component*>>::mapped_type& typed =
            m_components.items[std::type_index(typeid(*inComponent))];

        typed.push_back(inComponent);

        m_components.count++;

        attachObject(inComponent, Component::TAG_ID);

        if (isLoaded() && m_runtime.deferredLoads == 0)
        {
            loadObject(inComponent);
        }

        if (!m_components.observable.isEmpty())
        {
            m_components.observable.next(getComponents());
        }

        return inComponent;
    }

    bool Scene::hasActors() const
    {
        return m_actors.count > 0;
    }

    std::vector<Actor*> Scene::getActors() const
    {
        std::vector<Actor*> result;

        result.reserve(m_actors.count);

        for (const auto& [type, actors] : m_actors.items)
        {
            result.insert(result.end(), actors.begin(), actors.end());
        }

        return result;
    }

    Actor* Scene::getActor(const String& inId) const
    {
        return dynamic_cast<Actor*>(getObject(inId));
    }

    bool Scene::hasActor(const String& inId) const
    {
        return getActor(inId) != nullptr;
    }

    void Scene::removeActor(Actor* inActor)
    {
        if (!inActor)
        {
            return;
        }

        if (!ownsObjects())
        {
            const std::type_index type(typeid(*inActor));

            runOnOwner([this, inActor, type]() { unlinkActor(inActor, type); });

            return;
        }

        unlinkActor(inActor, std::type_index(typeid(*inActor)));
    }

    void Scene::unlinkActor(Actor* inActor, const std::type_index& inType)
    {
        auto typed = m_actors.items.find(inType);

        if (typed == m_actors.items.end())
        {
            return;
        }

        auto found = std::find(typed->second.begin(), typed->second.end(), inActor);

        if (found == typed->second.end())
        {
            return;
        }

        forgetId(inActor);
        typed->second.erase(found);

        m_actors.count--;

        if (typed->second.empty())
        {
            m_actors.items.erase(typed);
        }

        if (!m_actors.observable.isEmpty())
        {
            m_actors.observable.next(getActors());
        }
    }

    SceneActorsSubscription Scene::watchActors(
        SceneActorsSubscription::NextCallback     inNext,
        SceneActorsSubscription::ErrorCallback    inError,
        SceneActorsSubscription::CompleteCallback inComplete
    )
    {
        return m_actors.observable.subscribe(inNext, inError, inComplete).next(getActors());
    }

    bool Scene::hasComponents() const
    {
        return m_components.count > 0;
    }

    std::vector<Component*> Scene::getComponents() const
    {
        std::vector<Component*> result;

        result.reserve(m_components.count);

        for (const auto& [type, components] : m_components.items)
        {
            result.insert(result.end(), components.begin(), components.end());
        }

        return result;
    }

    Component* Scene::getComponent(const String& inId) const
    {
        return dynamic_cast<Component*>(getObject(inId));
    }

    void Scene::removeComponent(Component* inComponent)
    {
        if (!inComponent)
        {
            return;
        }

        if (!ownsObjects())
        {
            const std::type_index type(typeid(*inComponent));

            runOnOwner([this, inComponent, type]() { unlinkComponent(inComponent, type); });

            return;
        }

        unlinkComponent(inComponent, std::type_index(typeid(*inComponent)));
    }

    void Scene::unlinkComponent(Component* inComponent, const std::type_index& inType)
    {
        auto typed = m_components.items.find(inType);

        if (typed == m_components.items.end())
        {
            return;
        }

        auto found = std::find(typed->second.begin(), typed->second.end(), inComponent);

        if (found == typed->second.end())
        {
            return;
        }

        forgetId(inComponent);
        typed->second.erase(found);

        m_components.count--;

        if (typed->second.empty())
        {
            m_components.items.erase(typed);
        }

        if (!m_components.observable.isEmpty())
        {
            m_components.observable.next(getComponents());
        }
    }

    SceneComponentsSubscription Scene::watchComponents(
        SceneComponentsSubscription::NextCallback     inNext,
        SceneComponentsSubscription::ErrorCallback    inError,
        SceneComponentsSubscription::CompleteCallback inComplete
    )
    {
        return m_components.observable.subscribe(inNext, inError, inComplete).next(getComponents());
    }

    bool Scene::hasObject(const String& inId) const
    {
        return getObject(inId) != nullptr;
    }

    Object* Scene::getObject(const String& inId) const
    {
        if (inId.isEmpty())
        {
            return nullptr;
        }

        const auto found = m_ids.objects.find(inId);

        if (found == m_ids.objects.end() || !found->second || found->second->isNative())
        {
            return nullptr;
        }

        return found->second;
    }

    void Scene::assignUniqueId(Object* inObject, const String& inFallback)
    {
        if (!inObject)
        {
            return;
        }

        String typeName = inObject->getTypeName();

        if (typeName.isEmpty())
        {
            typeName = inFallback;
        }

        inObject->m_id = makeUniqueId(typeName);
        rememberId(inObject);
    }

    void Scene::attachObject(Object* inObject, const String& inFallback)
    {
        if (!inObject)
        {
            return;
        }

        ensureUniqueId(inObject->getId(), inObject);
        inObject->setScene(this);

        if (inObject->m_id.isEmpty())
        {
            assignUniqueId(inObject, inFallback);

            return;
        }

        rememberId(inObject);
    }

    void Scene::ensureUniqueId(const String& inId, const Object* inIgnored) const
    {
        if (inId.isEmpty() || (inIgnored && inIgnored->isNative()))
        {
            return;
        }

        Object* existing = getObject(inId);

        if (existing && existing != inIgnored)
        {
            throw std::runtime_error("An object with the ID " + inId.toStandard() + " already exists in the scene");
        }
    }

    void Scene::setObjectId(Object* inObject, const String& inId)
    {
        if (!inObject || inObject->m_id.equals(inId))
        {
            return;
        }

        ensureUniqueId(inId, inObject);

        forgetId(inObject);

        inObject->m_id = inId;
        rememberId(inObject);
    }

    String Scene::makeUniqueId(const String& inBase)
    {
        const auto    serial    = m_ids.serial.find(inBase);
        std::uint32_t index     = serial == m_ids.serial.end() ? 1 : serial->second;
        String        candidate = index <= 1 ? inBase : String::sSprint("%s%u", inBase.toChar(), index);

        while (hasObject(candidate))
        {
            index++;

            candidate = String::sSprint("%s%u", inBase.toChar(), index);
        }

        m_ids.serial[inBase] = index + 1;

        return candidate;
    }

    void Scene::rememberId(Object* inObject)
    {
        if (!inObject || inObject->m_id.isEmpty() || inObject->isNative())
        {
            return;
        }

        m_ids.objects[inObject->m_id] = inObject;
    }

    void Scene::forgetId(const Object* inObject)
    {
        if (!inObject || inObject->m_id.isEmpty())
        {
            return;
        }

        const auto found = m_ids.objects.find(inObject->m_id);

        if (found != m_ids.objects.end() && found->second == inObject)
        {
            m_ids.objects.erase(found);
        }
    }

    void Scene::tickActors(float inDeltaTime)
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Tick", "Actors");

        std::vector<Actor*> actors;

        actors.reserve(m_actors.count);

        for (const auto& [type, typed] : m_actors.items)
        {
            for (Actor* actor : typed)
            {
                if (!actor)
                {
                    continue;
                }

                if (isSimulationPaused())
                {
                    continue;
                }

                actors.push_back(actor);
            }
        }

        for (Actor* actor : actors)
        {
            actor->tick(inDeltaTime);
        }
    }

    void Scene::deleteActors()
    {
        for (auto& [type, actors] : m_actors.items)
        {
            for (Actor* actor : actors)
            {
                forgetId(actor);

                delete actor;
                actor = nullptr;
            }
        }

        m_actors.items.clear();

        m_actors.count = 0;
    }

    void Scene::tickComponents(float inDeltaTime)
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Tick", "Components");

        if (!isSimulationPaused())
        {
            if (Instance* instance = getInstance())
            {
                CPhysics::dispatchContacts(instance->getKerb());
            }
        }

        std::vector<Component*> components;

        components.reserve(m_components.count);

        for (const auto& [type, typed] : m_components.items)
        {
            for (Component* component : typed)
            {
                if (!component)
                {
                    continue;
                }

                if (isSimulationPaused())
                {
                    continue;
                }

                components.push_back(component);
            }
        }

        for (Component* component : components)
        {
            component->tick(inDeltaTime);
        }
    }

    bool Scene::isSimulationPaused() const
    {
        const Instance* instance = getInstance();

        return instance && instance->isState(InstanceSystem::Scene, InstanceState::Paused);
    }

    void Scene::deleteComponents()
    {
        for (auto& [type, components] : m_components.items)
        {
            for (Component* component : components)
            {
                forgetId(component);

                delete component;
                component = nullptr;
            }
        }

        m_components.items.clear();

        m_components.count = 0;
    }

    void Scene::flushSpatial()
    {
        CH_TRACER_SCOPE_SLICE("Scene", "Spatial", "Flush");

        for (auto& [type, actors] : m_actors.items)
        {
            for (Actor* actor : actors)
            {
                if (actor && actor->consumeSpatialDirty())
                {
                    updateSpatial(actor);
                }
            }
        }

        for (auto& [type, components] : m_components.items)
        {
            for (Component* component : components)
            {
                if (component && component->consumeSpatialDirty())
                {
                    updateSpatial(component);
                }
            }
        }
    }

    void Scene::updateSpatial(Object* inObject)
    {
        if (!inObject)
        {
            return;
        }

        if (!ownsObjects())
        {
            runOnOwner([this, inObject]() { updateSpatial(inObject); });

            return;
        }

        m_spatial.cellKeys.clear();
        collectCellKeys(inObject, m_spatial.cellKeys);

        auto found = m_spatial.objectCells.find(inObject);

        if (found != m_spatial.objectCells.end() && found->second == m_spatial.cellKeys)
        {
            return;
        }

        const bool bFoundEnd = static_cast<bool>(found != m_spatial.objectCells.end());

        if (bFoundEnd)
        {
            for (std::uint64_t key : found->second)
            {
                eraseFromCell(inObject, key);
            }

            found->second = m_spatial.cellKeys;
        }

        if (!bFoundEnd)
        {
            found = m_spatial.objectCells.emplace(inObject, m_spatial.cellKeys).first;
        }

        for (std::uint64_t key : found->second)
        {
            insertIntoCell(inObject, key);
        }
    }

    void Scene::removeSpatial(Object* inObject)
    {
        if (!inObject)
        {
            return;
        }

        if (!ownsObjects())
        {
            runOnOwner([this, inObject]() { removeSpatial(inObject); });

            return;
        }

        auto found = m_spatial.objectCells.find(inObject);

        if (found == m_spatial.objectCells.end())
        {
            return;
        }

        for (std::uint64_t key : found->second)
        {
            eraseFromCell(inObject, key);
        }

        m_spatial.objectCells.erase(found);
    }

    float Scene::getCellSize() const
    {
        return m_spatial.cellSize;
    }

    void Scene::setCellSize(float inValue)
    {
        m_spatial.cellSize = inValue;
    }

    std::uint64_t Scene::makeCellKey(int inX, int inY, int inZ) const
    {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(inX) & 0x1FFFFF) << 42) |
               (static_cast<std::uint64_t>(static_cast<std::uint32_t>(inY) & 0x1FFFFF) << 21) |
               (static_cast<std::uint64_t>(static_cast<std::uint32_t>(inZ) & 0x1FFFFF));
    }

    std::uint64_t Scene::makeCellKey(const Vec3& inPosition) const
    {
        return makeCellKey(
            static_cast<int>(std::floor(inPosition.x / m_spatial.cellSize)),
            static_cast<int>(std::floor(inPosition.y / m_spatial.cellSize)),
            static_cast<int>(std::floor(inPosition.z / m_spatial.cellSize))
        );
    }

    void Scene::collectCellKeys(const Object* inObject, std::vector<std::uint64_t>& outKeys) const
    {
        const Bounds3D& bounds = inObject->getBounds();
        const Vec3&     min    = bounds.getMin().transformed;
        const Vec3&     max    = bounds.getMax().transformed;

        const bool bIsInvalid = !std::isfinite(min.x) || !std::isfinite(min.y) || !std::isfinite(min.z) ||
                                !std::isfinite(max.x) || !std::isfinite(max.y) || !std::isfinite(max.z) ||
                                min.x > max.x || min.y > max.y || min.z > max.z;

        if (bIsInvalid)
        {
            const Vec3& translation = inObject->getTranslation();

            if (!std::isfinite(translation.x) || !std::isfinite(translation.y) || !std::isfinite(translation.z))
            {
                outKeys.push_back(makeCellKey(0, 0, 0));

                return;
            }

            outKeys.push_back(makeCellKey(translation));

            return;
        }

        int minX = static_cast<int>(std::floor(min.x / m_spatial.cellSize));
        int minY = static_cast<int>(std::floor(min.y / m_spatial.cellSize));
        int minZ = static_cast<int>(std::floor(min.z / m_spatial.cellSize));
        int maxX = static_cast<int>(std::floor(max.x / m_spatial.cellSize));
        int maxY = static_cast<int>(std::floor(max.y / m_spatial.cellSize));
        int maxZ = static_cast<int>(std::floor(max.z / m_spatial.cellSize));

        static constexpr int MAX_SPAN = 32;
        maxX                          = std::min(maxX, minX + MAX_SPAN);
        maxY                          = std::min(maxY, minY + MAX_SPAN);
        maxZ                          = std::min(maxZ, minZ + MAX_SPAN);

        outKeys.reserve(
            static_cast<std::size_t>(maxX - minX + 1) * static_cast<std::size_t>(maxY - minY + 1) *
            static_cast<std::size_t>(maxZ - minZ + 1)
        );

        for (int x = minX; x <= maxX; x++)
        {
            for (int y = minY; y <= maxY; y++)
            {
                for (int z = minZ; z <= maxZ; z++)
                {
                    outKeys.push_back(makeCellKey(x, y, z));
                }
            }
        }
    }

    void Scene::insertIntoCell(Object* inObject, std::uint64_t inKey)
    {
        SceneSpatialCell& cell = m_spatial.cells[inKey];

        if (cell.objects.empty())
        {
            const int x = static_cast<int>((inKey >> 42) & 0x1FFFFF);
            const int y = static_cast<int>((inKey >> 21) & 0x1FFFFF);
            const int z = static_cast<int>(inKey & 0x1FFFFF);

            const auto restore = [](int inValue) -> int { return inValue >= 0x100000 ? inValue - 0x200000 : inValue; };

            const int cellX = restore(x);
            const int cellY = restore(y);
            const int cellZ = restore(z);

            cell.min = Vec3(
                static_cast<float>(cellX) * m_spatial.cellSize,
                static_cast<float>(cellY) * m_spatial.cellSize,
                static_cast<float>(cellZ) * m_spatial.cellSize
            );
            cell.max =
                Vec3(cell.min.x + m_spatial.cellSize, cell.min.y + m_spatial.cellSize, cell.min.z + m_spatial.cellSize);
        }

        if (std::find(cell.objects.begin(), cell.objects.end(), inObject) != cell.objects.end())
        {
            return;
        }

        cell.objects.push_back(inObject);
    }

    void Scene::eraseFromCell(Object* inObject, std::uint64_t inKey)
    {
        auto found = m_spatial.cells.find(inKey);

        if (found == m_spatial.cells.end())
        {
            return;
        }

        std::vector<Object*>& objects = found->second.objects;
        auto                  object  = std::find(objects.begin(), objects.end(), inObject);

        if (object != objects.end())
        {
            *object = objects.back();

            objects.pop_back();
        }

        if (objects.empty())
        {
            m_spatial.cells.erase(found);
        }
    }
}
