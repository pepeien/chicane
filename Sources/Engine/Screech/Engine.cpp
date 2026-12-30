#include "Chicane/Screech/Engine.hpp"

#include <algorithm>
#include <stdexcept>

#include "Chicane/Screech/Device.hpp"
#include "Chicane/Screech/Sound.hpp"

#include <miniaudio.h>

namespace Chicane
{
    namespace Screech
    {
        Engine::Engine()
        {
            initContext();
            initBackend();
        }

        Engine::~Engine()
        {
            destroyBackend();
            destroyContext();
        }

        void* Engine::getContext()
        {
            return m_context;
        }

        void* Engine::getBackend()
        {
            return m_backend;
        }

        std::vector<Device> Engine::getDevices() const
        {
            if (!has(m_flags, EngineFlags::ContextInitialized) || !m_context)
            {
                throw std::runtime_error("Sound context wasn't initialized");
            }

            ma_device_info* outputs     = nullptr;
            ma_uint32       outputCount = 0U;

            ma_device_info* inputs     = nullptr;
            ma_uint32       inputCount = 0U;

            if (ma_context_get_devices(
                    static_cast<ma_context*>(m_context),
                    &outputs,
                    &outputCount,
                    &inputs,
                    &inputCount
                ) != MA_SUCCESS)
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

        void Engine::resume()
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

        void Engine::pause()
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

        void Engine::stop()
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

        void Engine::initContext()
        {
            if (has(m_flags, EngineFlags::ContextInitialized))
            {
                return;
            }

            ma_context* context = new ma_context();

            if (ma_context_init(NULL, 0, NULL, context) != MA_SUCCESS)
            {
                delete context;

                throw std::runtime_error("Failed to initialize audio context");
            }

            m_context = context;
            m_flags |= EngineFlags::ContextInitialized;
        }

        void Engine::destroyContext()
        {
            if (!has(m_flags, EngineFlags::ContextInitialized))
            {
                return;
            }

            ma_context_uninit(static_cast<ma_context*>(m_context));
            delete static_cast<ma_context*>(m_context);
            m_context = nullptr;
            m_flags &= ~EngineFlags::ContextInitialized;
        }

        void Engine::initBackend()
        {
            if (has(m_flags, EngineFlags::BackendInitialized))
            {
                return;
            }

            ma_engine*       backend = new ma_engine();
            ma_engine_config config  = ma_engine_config_init();
            config.pContext          = static_cast<ma_context*>(m_context);

            if (ma_engine_init(&config, backend) != MA_SUCCESS)
            {
                delete backend;

                throw std::runtime_error("Failed to initialize audio engine");
            }

            m_backend = backend;
            m_flags |= EngineFlags::BackendInitialized;
        }

        void Engine::destroyBackend()
        {
            if (!has(m_flags, EngineFlags::BackendInitialized))
            {
                return;
            }

            ma_engine* backend = static_cast<ma_engine*>(m_backend);

            ma_engine_stop(backend);
            releaseSounds();
            ma_engine_uninit(backend);

            delete backend;
            m_backend = nullptr;
            m_flags &= ~EngineFlags::BackendInitialized;
        }

        void Engine::track(Sound* inSound)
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

        void Engine::untrack(Sound* inSound)
        {
            std::lock_guard<std::mutex> lock(m_soundsMutex);

            m_sounds.erase(std::remove(m_sounds.begin(), m_sounds.end(), inSound), m_sounds.end());
        }

        void Engine::releaseSounds()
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
