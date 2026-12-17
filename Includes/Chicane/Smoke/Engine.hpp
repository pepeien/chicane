#pragma once

#include <memory>
#include <mutex>
#include <vector>

#include "Chicane/Box/Engine.hpp"
#include "Chicane/Core/FileSystem.hpp"

#include "Chicane/Smoke.hpp"
#include "Chicane/Smoke/Particle.hpp"
#include "Chicane/Smoke/PlayInfo.hpp"
#include "Chicane/Smoke/System.hpp"

namespace Chicane
{
    namespace Smoke
    {
        class CHICANE_SMOKE Engine
        {
        public:
            explicit Engine(Box::Engine& inBox);
            ~Engine();
            Engine(const Engine&)            = delete;
            Engine(Engine&&)            = delete;

        public:
            Engine& operator=(const Engine&) = delete;
            Engine& operator=(Engine&&) = delete;

        public:
            void tick(float inDeltaTime);
            void clear();
            void play(const FileSystem::Path& inFilePath, const PlayInfo& inPlay);
            Particle::List getParticles() const;
            std::uint32_t getParticleCount() const;

        private:
            Box::Engine&                         m_box;
            mutable std::mutex                   m_mutex;
            std::vector<std::unique_ptr<System>> m_systems;
        };
    }
}
