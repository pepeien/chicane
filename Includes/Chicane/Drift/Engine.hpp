#pragma once

#include <memory>
#include <unordered_map>

#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Transformable.hpp"
#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Queue.hpp"

namespace Chicane
{
    namespace Drift
    {
        class CHICANE_DRIFT Engine
        {
        public:
            Engine()              = default;
            ~Engine()             = default;
            Engine(const Engine&) = delete;
            Engine(Engine&&)      = delete;

        public:
            Engine& operator=(const Engine&) = delete;
            Engine& operator=(Engine&&)      = delete;

        public:
            // Status
            bool has(const String& inName) const;
            bool isPlaying(const Transformable& inTarget) const;

            // Lifecycle
            void tick(float inDeltaTime);
            void clear();

            // Clip
            void add(const Clip& inClip);
            void remove(const String& inName);

            // Playback
            void play(Transformable& inTarget, const String& inClip);
            void enqueue(Transformable& inTarget, const String& inClip);
            void stop(Transformable& inTarget);
            void unbind(Transformable& inTarget);

        private:
            // Binding
            Queue* binding(Transformable& inTarget, bool bInShouldCreate);

        private:
            // Clip
            std::unordered_map<String, Clip>                           m_clips;

            // Binding
            std::unordered_map<Transformable*, std::unique_ptr<Queue>> m_bindings;
        };
    }
}
