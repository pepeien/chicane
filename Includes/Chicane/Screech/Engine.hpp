#pragma once

#include <mutex>
#include <vector>

#include "Chicane/Screech.hpp"
#include "Chicane/Screech/Device.hpp"
#include "Chicane/Screech/Engine/Flags.hpp"

namespace Chicane
{
    namespace Screech
    {
        struct Sound;

        class CHICANE_SCREECH Engine
        {
            friend struct Sound;

        public:
            Engine();
            ~Engine();
            Engine(const Engine&) = delete;
            Engine(Engine&&)      = delete;

        public:
            Engine& operator=(const Engine&) = delete;
            Engine& operator=(Engine&&)      = delete;

        public:
            // Context
            void* getContext();
            void* getBackend();
            std::vector<Device> getDevices() const;

            // Playback
            void resume();
            void pause();
            void stop();

        private:
            // Context
            void initContext();
            void destroyContext();

            // Backend
            void initBackend();
            void destroyBackend();

            // Sound
            void track(Sound* inSound);
            void untrack(Sound* inSound);
            void releaseSounds();

        private:
            // Flags
            EngineFlags         m_flags = EngineFlags::None;

            // Context
            void*               m_context = nullptr;

            // Backend
            void*               m_backend = nullptr;

            // Sound
            std::mutex          m_soundsMutex;
            std::vector<Sound*> m_sounds;
        };
    }
}
