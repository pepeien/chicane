#pragma once

#include <memory>
#include <unordered_map>

#include "Chicane/Core/String.hpp"
#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Queue.hpp"

namespace Chicane
{
    class Transformable;

    namespace Drift
    {
        class CHICANE_DRIFT Engine
        {
        public:
            Engine()  = default;
            ~Engine() = default;

            Engine(const Engine&)            = delete;
            Engine& operator=(const Engine&) = delete;

            Engine(Engine&&)            = delete;
            Engine& operator=(Engine&&) = delete;

        public:
            void tick(float inDeltaTime);
            void clear();

            void add(const Clip& inClip);
            void remove(const String& inName);
            bool has(const String& inName) const;

            void play(Transformable& inTarget, const String& inClip);
            void enqueue(Transformable& inTarget, const String& inClip);
            void stop(Transformable& inTarget);
            void unbind(Transformable& inTarget);

            bool isPlaying(const Transformable& inTarget) const;

        private:
            Queue* binding(Transformable& inTarget, bool bInShouldCreate);

        private:
            std::unordered_map<String, Clip>                           m_clips;
            std::unordered_map<Transformable*, std::unique_ptr<Queue>> m_bindings;
        };
    }
}
