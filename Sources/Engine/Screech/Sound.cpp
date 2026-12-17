#include "Chicane/Screech/Sound.hpp"

#include <stdexcept>

#include <miniaudio.h>

#include "Chicane/Screech.hpp"

namespace Chicane
{
    namespace Screech
    {
        struct Sound::Implementation
        {
        public:
            bool       bHasDecoder = false;
            bool       bHasSound   = false;
            ma_decoder decoder {};
            ma_sound   sound {};
            Sound::Raw data;
        };

        Sound::Sound()
            : m_bAlive(true),
              m_status(SoundStatus::Stopped),
              m_settings({}),
              m_manager(nullptr),
              m_data(std::make_unique<Implementation>())
        {}

        Sound::~Sound()
        {
            shutdown();
        }

        void Sound::shutdown()
        {
            m_bAlive.store(false, std::memory_order_release);

            if (m_manager)
            {
                Manager* manager = m_manager;
                m_manager        = nullptr;
                manager->untrack(this);
            }

            if (m_data->bHasSound)
            {
                ma_sound_set_end_callback(&m_data->sound, NULL, NULL);
                ma_sound_stop(&m_data->sound);
                ma_sound_uninit(&m_data->sound);
                m_data->bHasSound = false;
            }

            if (m_data->bHasDecoder)
            {
                ma_decoder_uninit(&m_data->decoder);
                m_data->bHasDecoder = false;
            }

            m_status = SoundStatus::Stopped;
        }

        void Sound::setData(const Raw& inValue, Manager& inManager)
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

            m_data->bHasDecoder = true;

            if (ma_sound_init_from_data_source(static_cast<ma_engine*>(inManager.getEngine()),
                                               &m_data->decoder,
                                               MA_SOUND_FLAG_DECODE,
                                               NULL,
                                               &m_data->sound) != MA_SUCCESS)
            {
                ma_decoder_uninit(&m_data->decoder);
                m_data->bHasDecoder = false;

                throw std::runtime_error("Failed to initialize sound from decoder");
            }

            m_data->bHasSound = true;
            m_manager         = &inManager;
            m_bAlive.store(true, std::memory_order_release);
            inManager.track(this);
        }

        bool Sound::isPlaying() const
        {
            return m_status == SoundStatus::Playing;
        }

        bool Sound::play(std::function<void()> inCallback)
        {
            (void)inCallback;

            if (!m_data->bHasSound)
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
                this);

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
            if (!m_data->bHasSound || isPaused())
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
            if (!m_data->bHasSound || !isPaused())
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
            if (!m_data->bHasSound || isStopped())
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
