#include "Chicane/Screech/Sound.hpp"

#include <stdexcept>

#include <miniaudio.h>

#include "Chicane/Screech.hpp"
#include "Chicane/Screech/Sound/Implementation/Flags.hpp"

namespace Chicane
{
    namespace Screech
    {
        struct SoundImplementation
        {
        public:
            // Flags
            SoundImplementationFlags flags = SoundImplementationFlags::None;

            // Decoder
            ma_decoder decoder{};

            // Sound
            ma_sound sound{};

            // Data
            SoundRaw data;
        };

        Sound::Sound()
            : m_bAlive(true),
              m_status(SoundStatus::Stopped),
              m_settings({}),
              m_engine(nullptr),
              m_data(std::make_unique<SoundImplementation>())
        {}

        Sound::~Sound()
        {
            shutdown();
        }

        void Sound::shutdown()
        {
            m_bAlive.store(false, std::memory_order_release);

            if (m_engine)
            {
                Engine* engine = m_engine;
                m_engine       = nullptr;
                engine->untrack(this);
            }

            if (has(m_data->flags, SoundImplementationFlags::HasSound))
            {
                ma_sound_set_end_callback(&m_data->sound, NULL, NULL);
                ma_sound_stop(&m_data->sound);
                ma_sound_uninit(&m_data->sound);
                m_data->flags &= ~SoundImplementationFlags::HasSound;
            }

            if (has(m_data->flags, SoundImplementationFlags::HasDecoder))
            {
                ma_decoder_uninit(&m_data->decoder);
                m_data->flags &= ~SoundImplementationFlags::HasDecoder;
            }

            m_status = SoundStatus::Stopped;
        }

        void Sound::setData(const SoundRaw& inValue, Engine& inEngine)
        {
            shutdown();

            if (inValue.size() <= 0 || inValue.data() == nullptr)
            {
                throw std::runtime_error("Sound source is empty");
            }

            if (ma_decoder_init_memory(inValue.data(), inValue.size(), NULL, &m_data->decoder) != MA_SUCCESS)
            {
                throw std::runtime_error("Failed to initialize sound decoder");
            }

            m_data->flags |= SoundImplementationFlags::HasDecoder;

            if (ma_sound_init_from_data_source(
                    static_cast<ma_engine*>(inEngine.getBackend()),
                    &m_data->decoder,
                    MA_SOUND_FLAG_DECODE,
                    NULL,
                    &m_data->sound
                ) != MA_SUCCESS)
            {
                ma_decoder_uninit(&m_data->decoder);
                m_data->flags &= ~SoundImplementationFlags::HasDecoder;

                throw std::runtime_error("Failed to initialize sound from decoder");
            }

            m_data->flags |= SoundImplementationFlags::HasSound;
            m_engine = &inEngine;
            m_bAlive.store(true, std::memory_order_release);
            inEngine.track(this);
        }

        bool Sound::isPlaying() const
        {
            return m_status == SoundStatus::Playing;
        }

        bool Sound::play(std::function<void()> inCallback)
        {
            (void)inCallback;

            if (!has(m_data->flags, SoundImplementationFlags::HasSound))
            {
                return false;
            }

            if (!stop())
            {
                return false;
            }

            ma_sound_seek_to_pcm_frame(&m_data->sound, 0);
            ma_sound_set_looping(&m_data->sound, MA_FALSE);
            ma_sound_set_volume(&m_data->sound, m_settings.volume);
            ma_sound_set_pitch(&m_data->sound, m_settings.speed);
            ma_sound_set_end_callback(
                &m_data->sound,
                [](void* pUserData, ma_sound*)
                {
                    Sound* context = static_cast<Sound*>(pUserData);
                    if (!context->m_bAlive.load(std::memory_order_acquire))
                    {
                        return;
                    }

                    context->m_status = SoundStatus::Stopped;
                },
                this
            );

            if (ma_sound_start(&m_data->sound) != MA_SUCCESS)
            {
                throw std::runtime_error("Failed to start the sound playback");
            }

            m_status = SoundStatus::Playing;

            return true;
        }

        bool Sound::isPaused() const
        {
            return m_status == SoundStatus::Paused;
        }

        bool Sound::pause()
        {
            if (!has(m_data->flags, SoundImplementationFlags::HasSound) || isPaused())
            {
                return true;
            }

            if (ma_sound_stop(&m_data->sound) != MA_SUCCESS)
            {
                throw std::runtime_error("Failed to pause the sound playback");
            }

            m_status = SoundStatus::Paused;

            return true;
        }

        bool Sound::resume()
        {
            if (!has(m_data->flags, SoundImplementationFlags::HasSound) || !isPaused())
            {
                return true;
            }

            if (ma_sound_start(&m_data->sound) != MA_SUCCESS)
            {
                throw std::runtime_error("Failed to resume the sound playback");
            }

            m_status = SoundStatus::Playing;

            return true;
        }

        bool Sound::isStopped() const
        {
            return m_status == SoundStatus::Stopped;
        }

        bool Sound::stop()
        {
            if (!has(m_data->flags, SoundImplementationFlags::HasSound) || isStopped())
            {
                return true;
            }

            ma_sound_set_end_callback(&m_data->sound, NULL, NULL);

            if (ma_sound_stop(&m_data->sound) != MA_SUCCESS)
            {
                throw std::runtime_error("Failed to stop the sound playback");
            }

            m_status = SoundStatus::Stopped;

            return true;
        }
    }
}
