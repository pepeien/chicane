#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

#include "Chicane/Core/FileSystem.hpp"

#include "Chicane/Screech.hpp"
#include "Chicane/Screech/Engine.hpp"
#include "Chicane/Screech/Sound/Implementation.hpp"
#include "Chicane/Screech/Sound/Raw.hpp"
#include "Chicane/Screech/Sound/Settings.hpp"
#include "Chicane/Screech/Sound/Status.hpp"
#include "Chicane/Screech/Sound/Vendor.hpp"

namespace Chicane
{
    namespace Screech
    {
        struct CHICANE_SCREECH Sound
        {
        public:
            Sound();
            ~Sound();
            Sound(const Sound&) = delete;

        public:
            Sound& operator=(const Sound&) = delete;

        public:
            bool isPlaying() const;
            bool play(std::function<void()> inCallback = nullptr);
            bool isPaused() const;
            bool pause();
            bool resume();
            bool isStopped() const;
            bool stop();
            void setData(const SoundRaw& inValue, Engine& inEngine);
            void shutdown();

        private:
            // Flags
            std::atomic<bool>                    m_bAlive;

            // Status
            SoundStatus                          m_status;

            // Settings
            SoundSettings                        m_settings;

            // Engine
            Engine*                              m_engine;

            // Data
            std::unique_ptr<SoundImplementation> m_data;
        };
    }
}
