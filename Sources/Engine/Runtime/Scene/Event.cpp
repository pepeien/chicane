#include "Chicane/Runtime/Scene.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

#include "Chicane/Core/Worker/Pool.hpp"

#include "Chicane/Runtime/Scene/Event/Sink.hpp"

#include "Event/Snapshot.hpp"

namespace Chicane
{
    namespace
    {
        constexpr std::uint64_t LOCAL_TOKEN_BIT = 1ull << 63;
        constexpr int           MAX_CELL_PROBE  = 16;
    }

    std::uint64_t Scene::nextLocalToken()
    {
        const std::uint64_t token = m_events.next | LOCAL_TOKEN_BIT;

        m_events.next++;

        if (m_events.next == 0)
        {
            m_events.next = 1;
        }

        return token;
    }

    std::uint64_t Scene::listen(
        Object* inObject, const String& inName, std::function<void(const SceneEvent&)> inCallback
    )
    {
        if (!inObject || !inCallback || inName.isEmpty() || inObject->getScene() != this)
        {
            return 0;
        }

        const std::uint64_t token = nextLocalToken();

        if (!ownsObjects())
        {
            runOnOwner([this, inObject, inName, inCallback, token]() mutable
                       { addLocalListener(inObject, inName, std::move(inCallback), token); });

            return token;
        }

        addLocalListener(inObject, inName, inCallback, token);

        return token;
    }

    void Scene::addLocalListener(
        Object* inObject, const String& inName, std::function<void(const SceneEvent&)> inCallback, std::uint64_t inToken
    )
    {
        if (!inObject || !inCallback || inName.isEmpty() || inObject->getScene() != this)
        {
            return;
        }

        std::vector<SceneEventSlot>& slots    = m_events.listeners[inObject][inName];
        const bool                   bIsFirst = slots.empty();

        SceneEventSlot slot;
        slot.token    = inToken;
        slot.callback = std::move(inCallback);
        slots.push_back(std::move(slot));

        m_events.tokens[inToken] = {inObject, inName};

        if (bIsFirst)
        {
            m_events.names[inName].push_back(inObject);
        }
    }

    bool Scene::forgetLocalListener(std::uint64_t inToken)
    {
        if ((inToken & LOCAL_TOKEN_BIT) == 0)
        {
            return false;
        }

        const auto token = m_events.tokens.find(inToken);

        if (token == m_events.tokens.end())
        {
            return true;
        }

        Object*      object = token->second.object;
        const String name   = token->second.name;

        m_events.tokens.erase(token);

        const auto objectListeners = m_events.listeners.find(object);

        if (objectListeners == m_events.listeners.end())
        {
            releaseLocalName(object, name);

            return true;
        }

        const auto named = objectListeners->second.find(name);

        if (named == objectListeners->second.end())
        {
            releaseLocalName(object, name);

            return true;
        }

        std::vector<SceneEventSlot>& slots = named->second;

        slots.erase(
            std::remove_if(
                slots.begin(),
                slots.end(),
                [inToken](const SceneEventSlot& inSlot) { return inSlot.token == inToken; }
            ),
            slots.end()
        );

        if (!slots.empty())
        {
            return true;
        }

        objectListeners->second.erase(named);

        if (objectListeners->second.empty())
        {
            m_events.listeners.erase(objectListeners);
        }

        releaseLocalName(object, name);

        return true;
    }

    void Scene::releaseLocalName(Object* inObject, const String& inName)
    {
        const auto named = m_events.names.find(inName);

        if (named == m_events.names.end())
        {
            return;
        }

        std::vector<Object*>& objects = named->second;
        const auto            found   = std::find(objects.begin(), objects.end(), inObject);

        if (found != objects.end())
        {
            objects.erase(found);
        }

        if (objects.empty())
        {
            m_events.names.erase(named);
        }
    }

    void Scene::clearLocalListeners(Object* inObject)
    {
        if (!inObject)
        {
            return;
        }

        if (!ownsObjects())
        {
            runOnOwner([this, inObject]() { clearLocalListeners(inObject); });

            return;
        }

        const auto found = m_events.listeners.find(inObject);

        if (found == m_events.listeners.end())
        {
            return;
        }

        for (const auto& [name, slots] : found->second)
        {
            for (const SceneEventSlot& slot : slots)
            {
                m_events.tokens.erase(slot.token);
            }

            releaseLocalName(inObject, name);
        }

        m_events.listeners.erase(found);
    }

    void Scene::emitLocal(
        Object* inSource, const String& inName, const String& inData, float inMinRange, float inMaxRange
    )
    {
        if (!inSource || inName.isEmpty() || inSource->getScene() != this)
        {
            return;
        }

        if (!ownsObjects())
        {
            runOnOwner([this, inSource, inName, inData, inMinRange, inMaxRange]()
                       { emitLocal(inSource, inName, inData, inMinRange, inMaxRange); });

            return;
        }

        if (!std::isfinite(inMinRange) || !std::isfinite(inMaxRange) || m_spatial.cellSize <= 0.0f)
        {
            return;
        }

        const float minRange = std::max(0.0f, inMinRange);
        const float maxRange = inMaxRange;

        if (maxRange <= minRange)
        {
            return;
        }

        const auto listeners = m_events.names.find(inName);

        if (listeners == m_events.names.end() || listeners->second.empty() || !m_events.sink)
        {
            return;
        }

        const Vec3 origin = inSource->getTranslation();
        const int  minX   = static_cast<int>(std::floor((origin.x - maxRange) / m_spatial.cellSize));
        const int  maxX   = static_cast<int>(std::floor((origin.x + maxRange) / m_spatial.cellSize));
        const int  minY   = static_cast<int>(std::floor((origin.y - maxRange) / m_spatial.cellSize));
        const int  maxY   = static_cast<int>(std::floor((origin.y + maxRange) / m_spatial.cellSize));
        const int  minZ   = static_cast<int>(std::floor((origin.z - maxRange) / m_spatial.cellSize));
        const int  maxZ   = static_cast<int>(std::floor((origin.z + maxRange) / m_spatial.cellSize));
        const bool bIsProbe =
            (maxX - minX) <= MAX_CELL_PROBE && (maxY - minY) <= MAX_CELL_PROBE && (maxZ - minZ) <= MAX_CELL_PROBE;

        std::unordered_set<Object*> seen;
        SceneEventSnapshot          snapshot;
        snapshot.name     = inName;
        snapshot.data     = inData;
        snapshot.sourceId = inSource->getId();
        snapshot.source   = origin;
        snapshot.minRange = minRange;
        snapshot.maxRange = maxRange;

        const auto consider = [&](Object* inObject)
        {
            if (!inObject || inObject == inSource || !seen.insert(inObject).second)
            {
                return;
            }

            const auto objectListeners = m_events.listeners.find(inObject);

            if (objectListeners == m_events.listeners.end())
            {
                return;
            }

            const auto named = objectListeners->second.find(inName);

            if (named == objectListeners->second.end() || named->second.empty())
            {
                return;
            }

            SceneEventCandidate candidate;
            candidate.position = inObject->getTranslation();

            candidate.tokens.reserve(named->second.size());

            for (const SceneEventSlot& slot : named->second)
            {
                candidate.tokens.push_back(slot.token);
            }

            snapshot.candidates.push_back(std::move(candidate));
        };

        if (bIsProbe)
        {
            for (int x = minX; x <= maxX; x++)
            {
                for (int y = minY; y <= maxY; y++)
                {
                    for (int z = minZ; z <= maxZ; z++)
                    {
                        const auto cell = m_spatial.cells.find(makeCellKey(x, y, z));

                        if (cell == m_spatial.cells.end())
                        {
                            continue;
                        }

                        for (Object* object : cell->second.objects)
                        {
                            consider(object);
                        }
                    }
                }
            }

            for (Object* object : listeners->second)
            {
                if (m_spatial.objectCells.find(object) == m_spatial.objectCells.end())
                {
                    consider(object);
                }
            }
        }
        else
        {
            const Vec3                  boxMin(origin.x - maxRange, origin.y - maxRange, origin.z - maxRange);
            const Vec3                  boxMax(origin.x + maxRange, origin.y + maxRange, origin.z + maxRange);
            std::unordered_set<Object*> inside;

            for (const auto& entry : m_spatial.cells)
            {
                const SceneSpatialCell& cell = entry.second;

                if (cell.max.x < boxMin.x || cell.min.x > boxMax.x || cell.max.y < boxMin.y || cell.min.y > boxMax.y ||
                    cell.max.z < boxMin.z || cell.min.z > boxMax.z)
                {
                    continue;
                }

                for (Object* object : cell.objects)
                {
                    inside.insert(object);
                }
            }

            for (Object* object : listeners->second)
            {
                const bool bInside   = inside.find(object) != inside.end();
                const bool bUnplaced = m_spatial.objectCells.find(object) == m_spatial.objectCells.end();

                if (bInside || bUnplaced)
                {
                    consider(object);
                }
            }
        }

        if (snapshot.candidates.empty())
        {
            return;
        }

        std::shared_ptr<SceneEventSink> sink = m_events.sink;

        WorkerPool::sDetach(
            [sink, snapshot = std::move(snapshot)]() mutable
            {
                if (!sink || !sink->bIsOpen.load(std::memory_order_acquire))
                {
                    return;
                }

                for (const SceneEventCandidate& candidate : snapshot.candidates)
                {
                    const Vec3  delta    = candidate.position - snapshot.source;
                    const float distance = delta.length();

                    if (distance < snapshot.minRange || distance > snapshot.maxRange)
                    {
                        continue;
                    }

                    for (std::uint64_t token : candidate.tokens)
                    {
                        if (!sink->bIsOpen.load(std::memory_order_acquire))
                        {
                            return;
                        }

                        SceneEvent event;
                        event.name     = snapshot.name;
                        event.data     = snapshot.data;
                        event.sourceId = snapshot.sourceId;
                        event.distance = distance;

                        sink->hits.push({token, std::move(event)});
                    }
                }
            }
        );
    }

    void Scene::pumpLocalEvents()
    {
        if (!m_events.sink)
        {
            return;
        }

        for (SceneEventHit& hit : m_events.sink->hits.drain())
        {
            const auto token = m_events.tokens.find(hit.token);

            if (token == m_events.tokens.end())
            {
                continue;
            }

            const auto objectListeners = m_events.listeners.find(token->second.object);

            if (objectListeners == m_events.listeners.end())
            {
                continue;
            }

            const auto named = objectListeners->second.find(token->second.name);

            if (named == objectListeners->second.end())
            {
                continue;
            }

            std::function<void(const SceneEvent&)> callback;

            for (const SceneEventSlot& slot : named->second)
            {
                if (slot.token != hit.token)
                {
                    continue;
                }

                callback = slot.callback;

                break;
            }

            if (!callback)
            {
                continue;
            }

            hit.event.name = token->second.name;

            callback(hit.event);
        }
    }
}
