#include "Chicane/Runtime/Scene.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <utility>

#include "Chicane/Core/Worker/Pool.hpp"

#include "Chicane/Runtime/Scene/Event/Sink.hpp"

namespace Chicane
{
    namespace
    {
        constexpr std::uint64_t LOCAL_TOKEN_BIT = 1ull << 63;
        constexpr int           MAX_CELL_PROBE  = 16;

        struct SceneEventCandidate
        {
        public:
            Vec3                       position = Vec3::sZero();
            std::vector<std::uint64_t> tokens   = {};
        };

        struct SceneEventSnapshot
        {
        public:
            String                           name       = String::sEmpty();
            String                           data       = String::sEmpty();
            String                           sourceId   = String::sEmpty();
            Vec3                             source     = Vec3::sZero();
            float                            minRange   = 0.0f;
            float                            maxRange   = 0.0f;
            std::vector<SceneEventCandidate> candidates = {};
        };
    }

    std::uint64_t Scene::nextLocalToken()
    {
        const std::uint64_t token = m_localNext | LOCAL_TOKEN_BIT;
        m_localNext++;
        if (m_localNext == 0)
        {
            m_localNext = 1;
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

        std::vector<SceneEventSlot>& slots  = m_local[inObject][inName];
        const bool                   bFirst = slots.empty();

        SceneEventSlot slot;
        slot.token    = inToken;
        slot.callback = std::move(inCallback);
        slots.push_back(std::move(slot));

        m_localTokens[inToken] = {inObject, inName};

        if (bFirst)
        {
            m_localNames[inName].push_back(inObject);
        }
    }

    bool Scene::forgetLocalListener(std::uint64_t inToken)
    {
        if ((inToken & LOCAL_TOKEN_BIT) == 0)
        {
            return false;
        }

        const auto token = m_localTokens.find(inToken);
        if (token == m_localTokens.end())
        {
            return true;
        }

        Object*      object = token->second.object;
        const String name   = token->second.name;
        m_localTokens.erase(token);

        const auto objectListeners = m_local.find(object);
        if (objectListeners == m_local.end())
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
            m_local.erase(objectListeners);
        }

        releaseLocalName(object, name);

        return true;
    }

    void Scene::releaseLocalName(Object* inObject, const String& inName)
    {
        const auto named = m_localNames.find(inName);
        if (named == m_localNames.end())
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
            m_localNames.erase(named);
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

        const auto found = m_local.find(inObject);
        if (found == m_local.end())
        {
            return;
        }

        for (const auto& [name, slots] : found->second)
        {
            for (const SceneEventSlot& slot : slots)
            {
                m_localTokens.erase(slot.token);
            }

            releaseLocalName(inObject, name);
        }

        m_local.erase(found);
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

        if (!std::isfinite(inMinRange) || !std::isfinite(inMaxRange) || m_cellSize <= 0.0f)
        {
            return;
        }

        const float minRange = std::max(0.0f, inMinRange);
        const float maxRange = inMaxRange;
        if (maxRange <= minRange)
        {
            return;
        }

        const auto listeners = m_localNames.find(inName);
        if (listeners == m_localNames.end() || listeners->second.empty() || !m_localSink)
        {
            return;
        }

        const Vec3 origin = inSource->getTranslation();
        const int  minX   = static_cast<int>(std::floor((origin.x - maxRange) / m_cellSize));
        const int  maxX   = static_cast<int>(std::floor((origin.x + maxRange) / m_cellSize));
        const int  minY   = static_cast<int>(std::floor((origin.y - maxRange) / m_cellSize));
        const int  maxY   = static_cast<int>(std::floor((origin.y + maxRange) / m_cellSize));
        const int  minZ   = static_cast<int>(std::floor((origin.z - maxRange) / m_cellSize));
        const int  maxZ   = static_cast<int>(std::floor((origin.z + maxRange) / m_cellSize));
        const bool bProbe =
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

            const auto objectListeners = m_local.find(inObject);
            if (objectListeners == m_local.end())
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

        if (bProbe)
        {
            for (int x = minX; x <= maxX; x++)
            {
                for (int y = minY; y <= maxY; y++)
                {
                    for (int z = minZ; z <= maxZ; z++)
                    {
                        const auto cell = m_cells.find(makeCellKey(x, y, z));
                        if (cell == m_cells.end())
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
                if (m_objectCells.find(object) == m_objectCells.end())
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

            for (const auto& entry : m_cells)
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
                const bool bUnplaced = m_objectCells.find(object) == m_objectCells.end();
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

        std::shared_ptr<SceneEventSink> sink = m_localSink;
        WorkerPool::sDetach(
            [sink, snapshot = std::move(snapshot)]() mutable
            {
                if (!sink || !sink->bOpen.load(std::memory_order_acquire))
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
                        if (!sink->bOpen.load(std::memory_order_acquire))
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
        if (!m_localSink)
        {
            return;
        }

        for (SceneEventHit& hit : m_localSink->hits.drain())
        {
            const auto token = m_localTokens.find(hit.token);
            if (token == m_localTokens.end())
            {
                continue;
            }

            const auto objectListeners = m_local.find(token->second.object);
            if (objectListeners == m_local.end())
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
