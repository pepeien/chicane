#include "Chicane/Screech/Manager.hpp"

#include <algorithm>
#include <stdexcept>

#include "Chicane/Screech/Device.hpp"
#include "Chicane/Screech/Sound.hpp"

#include <miniaudio.h>

namespace Chicane
{
    namespace Screech
    {
        Manager::Manager()
        {
            initContext();
            initEngine();
        }

        Manager::~Manager()
        {
            destroyEngine();
            destroyContext();
        }

        void* Manager::getContext()
        {
            return m_context;
        }

        void* Manager::getEngine()
        {
            return m_engine;
        }

        std::vector<Device> Manager::getDevices() const
        {
            if (!m_bWasContextInitialized || !m_context)
            {
                throw std::runtime_error("Sound context wasn't initialized");
            }

            ma_device_info* outputs     = nullptr;
            ma_uint32       outputCount = 0U;

            ma_device_info* inputs     = nullptr;
            ma_uint32       inputCount = 0U;

            if (ma_context_get_devices(static_cast<ma_context*>(m_context),
                                       &outputs,
                                       &outputCount,
                                       &inputs,
                                       &inputCount) != MA_SUCCESS)
            {
                throw std::runtime_error("Failed to fetch audio devices");
            }

            std::vector<Device> result;

            for (ma_uint32 i = 0; i < outputCount; i += 1)
            {
                result.push_back(Device((void*)&outputs[i], DeviceType::Capture));
            }

            for (ma_uint32 i = 0; i < inputCount; i += 1)
            {
                result.push_back(Device((void*)&inputs[i], DeviceType::Playback));
            }

            return result;
        }

        void Manager::resume()
        {
            std::vector<Sound*> sounds;
            {
                std::lock_guard<std::mutex> lock(m_soundsMutex);
                sounds = m_sounds;
            }

            for (Sound* sound : sounds)
            {
                if (sound && sound->isPaused())
                {
                    sound->resume();
                }
            }
        }

        void Manager::pause()
        {
            std::vector<Sound*> sounds;
            {
                std::lock_guard<std::mutex> lock(m_soundsMutex);
                sounds = m_sounds;
            }

            for (Sound* sound : sounds)
            {
                if (sound && sound->isPlaying())
                {
                    sound->pause();
                }
            }
        }

        void Manager::stop()
        {
            std::vector<Sound*> sounds;
            {
                std::lock_guard<std::mutex> lock(m_soundsMutex);
                sounds = m_sounds;
            }

            for (Sound* sound : sounds)
            {
                if (sound && !sound->isStopped())
                {
                    sound->stop();
                }
            }
        }

        void Manager::initContext()
        {
            if (m_bWasContextInitialized)
            {
                return;
            }

            ma_context* context = new ma_context();
            if (ma_context_init(NULL, 0, NULL, context) != MA_SUCCESS)
            {
                delete context;

                throw std::runtime_error("Failed to initialize audio context");
            }

            m_context                = context;
            m_bWasContextInitialized = true;
        }

        void Manager::destroyContext()
        {
            if (!m_bWasContextInitialized)
            {
                return;
            }

            ma_context_uninit(static_cast<ma_context*>(m_context));
            delete static_cast<ma_context*>(m_context);
            m_context                = nullptr;
            m_bWasContextInitialized = false;
        }

        void Manager::initEngine()
        {
            if (m_bWasEngineInitialized)
            {
                return;
            }

            ma_engine*       engine = new ma_engine();
            ma_engine_config config = ma_engine_config_init();
            config.pContext         = static_cast<ma_context*>(m_context);
            if (ma_engine_init(&config, engine) != MA_SUCCESS)
            {
                delete engine;

                throw std::runtime_error("Failed to initialize audio engine");
            }

            m_engine                = engine;
            m_bWasEngineInitialized = true;
        }

        void Manager::destroyEngine()
        {
            if (!m_bWasEngineInitialized)
            {
                return;
            }

            ma_engine* engine = static_cast<ma_engine*>(m_engine);
            ma_engine_stop(engine);
            releaseSounds();
            ma_engine_uninit(engine);
            delete engine;
            m_engine                = nullptr;
            m_bWasEngineInitialized = false;
        }

        void Manager::track(Sound* inSound)
        {
            if (!inSound)
            {
                return;
            }

            std::lock_guard<std::mutex> lock(m_soundsMutex);
            if (std::find(m_sounds.begin(), m_sounds.end(), inSound) == m_sounds.end())
            {
                m_sounds.push_back(inSound);
            }
        }

        void Manager::untrack(Sound* inSound)
        {
            std::lock_guard<std::mutex> lock(m_soundsMutex);
            m_sounds.erase(std::remove(m_sounds.begin(), m_sounds.end(), inSound), m_sounds.end());
        }

        void Manager::releaseSounds()
        {
            std::vector<Sound*> sounds;
            {
                std::lock_guard<std::mutex> lock(m_soundsMutex);
                sounds.swap(m_sounds);
            }

            for (Sound* sound : sounds)
            {
                if (sound)
                {
                    sound->shutdown();
                }
            }
        }
    }
}
