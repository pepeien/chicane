#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

#include "Chicane/Core/FileSystem.hpp"

#include "Chicane/Screech.hpp"
#include "Chicane/Screech/Manager.hpp"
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
            struct Implementation;
            using Raw = std::vector<unsigned char>;

        public:
            Sound();
            ~Sound();
            Sound(const Sound&)            = delete;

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
            void setData(const Raw& inValue, Manager& inManager);
            void shutdown();

        private:
            std::atomic<bool>               m_bAlive;
            SoundStatus                     m_status;
            SoundSettings                   m_settings;
            Manager*                        m_manager;
            std::unique_ptr<Implementation> m_data;
        };
    }
}
