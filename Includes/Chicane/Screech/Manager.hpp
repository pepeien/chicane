#pragma once

#include <mutex>
#include <vector>

#include "Chicane/Screech.hpp"
#include "Chicane/Screech/Device.hpp"

namespace Chicane
{
    namespace Screech
    {
        struct Sound;

        class CHICANE_SCREECH Manager
        {
            friend struct Sound;

        public:
            Manager();

            virtual ~Manager();

        public:
            void* getContext();

            void* getEngine();

            std::vector<Device> getDevices() const;

            void resume();
            void pause();
            void stop();

        private:
            void initContext();
            void destroyContext();

            void initEngine();
            void destroyEngine();

            void track(Sound* inSound);
            void untrack(Sound* inSound);
            void releaseSounds();

        private:
            bool                m_bWasContextInitialized = false;
            bool                m_bWasEngineInitialized  = false;
            void*               m_context                = nullptr;
            void*               m_engine                 = nullptr;

            std::mutex          m_soundsMutex;
            std::vector<Sound*> m_sounds;
        };
    }
}
