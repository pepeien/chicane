#include "Chicane/Drift/Engine.hpp"

#include <memory>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Tracer.hpp"

#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Player.hpp"
#include "Chicane/Drift/Queue.hpp"
#include "Chicane/Drift/Track.hpp"

namespace Chicane
{
    namespace Drift
    {
        void applyPose(Transformable& inTarget, const std::vector<float>& inValue);

        constexpr const char* TRANSFORM_TRACK = "transform";

        static const Track* findApplyTrack(const Clip& inClip)
        {
            if (const Track* track = inClip.getTrack(TRANSFORM_TRACK))
            {
                return track;
            }

            if (inClip.tracks.size() == 1)
            {
                return &inClip.tracks.front();
            }

            return nullptr;
        }

        static void apply(Transformable& inTarget, const Queue& inQueue)
        {
            const Player* player = inQueue.getPlayer();

            if (!player)
            {
                return;
            }

            const Track* track = findApplyTrack(player->getClip());

            if (!track)
            {
                return;
            }

            applyPose(inTarget, inQueue.sample(track->name));
        }

        Queue* Engine::binding(Transformable& inTarget, bool bInShouldCreate)
        {
            auto found = m_bindings.find(&inTarget);

            if (found != m_bindings.end())
            {
                return found->second.get();
            }

            if (!bInShouldCreate)
            {
                return nullptr;
            }

            return m_bindings.insert_or_assign(&inTarget, std::make_unique<Queue>()).first->second.get();
        }

        void Engine::clear()
        {
            m_clips.clear();
            m_bindings.clear();
        }

        void Engine::tick(float inDeltaTime)
        {
            CH_TRACER_SCOPE_SLICE("Drift", "Engine", "Tick");

            for (auto& [target, queue] : m_bindings)
            {
                queue->tick(inDeltaTime);
                apply(*target, *queue);
            }
        }

        void Engine::add(const Clip& inClip)
        {
            if (inClip.name.isEmpty())
            {
                return;
            }

            m_clips.insert_or_assign(inClip.name, inClip);
        }

        void Engine::remove(const String& inName)
        {
            m_clips.erase(inName);

            for (auto& [target, queue] : m_bindings)
            {
                queue->remove(inName);
            }
        }

        bool Engine::has(const String& inName) const
        {
            return m_clips.find(inName) != m_clips.end();
        }

        void Engine::play(Transformable& inTarget, const String& inClip)
        {
            Queue* queue = binding(inTarget, true);

            if (!queue)
            {
                return;
            }

            const auto found = m_clips.find(inClip);

            if (found == m_clips.end())
            {
                return;
            }

            queue->add(found->second);
            queue->play(inClip);
        }

        void Engine::enqueue(Transformable& inTarget, const String& inClip)
        {
            Queue* queue = binding(inTarget, true);

            if (!queue)
            {
                return;
            }

            const auto found = m_clips.find(inClip);

            if (found == m_clips.end())
            {
                return;
            }

            queue->add(found->second);
            queue->enqueue(inClip);
        }

        void Engine::stop(Transformable& inTarget)
        {
            if (Queue* queue = binding(inTarget, false))
            {
                queue->stop();
            }
        }

        void Engine::unbind(Transformable& inTarget)
        {
            m_bindings.erase(&inTarget);
        }

        bool Engine::isPlaying(const Transformable& inTarget) const
        {
            const auto found = m_bindings.find(const_cast<Transformable*>(&inTarget));

            if (found == m_bindings.end())
            {
                return false;
            }

            return found->second->isPlaying();
        }
    }
}
