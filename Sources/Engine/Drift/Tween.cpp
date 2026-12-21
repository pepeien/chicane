#include "Chicane/Drift/Tween.hpp"

#include <algorithm>
#include <cmath>

#include "Chicane/Drift/Interpolation.hpp"

namespace Chicane
{
    namespace Drift
    {
        Tween::Tween()
            : m_status(Status::Stopped),
              m_flags(TweenFlags::None),
              m_range(),
              m_timing(),
              m_loop(Loop::Once),
              m_easing(EasingCurve::sEase()),
              m_onComplete()
        {}

        void Tween::play()
        {
            if (m_status == Status::Playing)
            {
                return;
            }

            if (m_status == Status::Stopped)
            {
                reset();
            }

            m_status = Status::Playing;

            setFlags(TweenFlags::Finished, false);
        }

        void Tween::pause()
        {
            if (m_status != Status::Playing)
            {
                return;
            }

            m_status = Status::Paused;
        }

        void Tween::stop()
        {
            m_status = Status::Stopped;

            reset();
        }

        void Tween::reset()
        {
            m_timing.elapsed = -std::max(0.0f, m_timing.delay);

            setFlags(TweenFlags::Finished, false);
        }

        void Tween::tick(float inDeltaTime)
        {
            if (m_status != Status::Playing)
            {
                return;
            }

            if (m_timing.duration <= 0.0f)
            {
                m_timing.elapsed = m_timing.duration;

                finish();

                return;
            }

            m_timing.elapsed += inDeltaTime * std::max(0.0f, m_timing.speed);

            if (m_timing.elapsed < m_timing.duration)
            {
                return;
            }

            if (m_loop == Loop::Once)
            {
                m_timing.elapsed = m_timing.duration;

                finish();

                return;
            }

            if (m_loop == Loop::Repeat)
            {
                m_timing.elapsed = std::fmod(m_timing.elapsed, m_timing.duration);

                return;
            }

            const float span = m_timing.duration * 2.0f;

            m_timing.elapsed = std::fmod(m_timing.elapsed, span);
        }

        bool Tween::isPlaying() const
        {
            return m_status == Status::Playing;
        }

        bool Tween::isPaused() const
        {
            return m_status == Status::Paused;
        }

        bool Tween::isStopped() const
        {
            return m_status == Status::Stopped;
        }

        bool Tween::isFinished() const
        {
            return hasFlags(TweenFlags::Finished);
        }

        bool Tween::hasStarted() const
        {
            return m_timing.elapsed >= 0.0f;
        }

        Status Tween::getStatus() const
        {
            return m_status;
        }

        TweenFlags Tween::getFlags() const
        {
            return m_flags;
        }

        void Tween::setFrom(const std::vector<float>& inValue)
        {
            m_range.from = inValue;
        }

        const std::vector<float>& Tween::getFrom() const
        {
            return m_range.from;
        }

        void Tween::setTo(const std::vector<float>& inValue)
        {
            m_range.to = inValue;
        }

        const std::vector<float>& Tween::getTo() const
        {
            return m_range.to;
        }

        void Tween::setDuration(float inValue)
        {
            m_timing.duration = std::max(0.0f, inValue);
        }

        float Tween::getDuration() const
        {
            return m_timing.duration;
        }

        void Tween::setDelay(float inValue)
        {
            m_timing.delay = std::max(0.0f, inValue);
        }

        float Tween::getDelay() const
        {
            return m_timing.delay;
        }

        void Tween::setSpeed(float inValue)
        {
            m_timing.speed = std::max(0.0f, inValue);
        }

        float Tween::getSpeed() const
        {
            return m_timing.speed;
        }

        void Tween::setLoop(Loop inValue)
        {
            m_loop = inValue;
        }

        Loop Tween::getLoop() const
        {
            return m_loop;
        }

        void Tween::setEasing(const EasingCurve& inValue)
        {
            m_easing = inValue;
        }

        const EasingCurve& Tween::getEasing() const
        {
            return m_easing;
        }

        float Tween::getElapsed() const
        {
            return m_timing.elapsed;
        }

        float Tween::getProgress() const
        {
            if (m_timing.duration <= 0.0f)
            {
                return 1.0f;
            }

            if (m_timing.elapsed <= 0.0f)
            {
                return 0.0f;
            }

            if (m_loop == Loop::PingPong)
            {
                const float span   = m_timing.duration * 2.0f;
                const float cycle  = std::fmod(m_timing.elapsed, span);
                const float linear = cycle <= m_timing.duration
                                         ? (cycle / m_timing.duration)
                                         : (1.0f - ((cycle - m_timing.duration) / m_timing.duration));

                return std::clamp(linear, 0.0f, 1.0f);
            }

            return std::clamp(m_timing.elapsed / m_timing.duration, 0.0f, 1.0f);
        }

        std::vector<float> Tween::getValue() const
        {
            return mix(m_range.from, m_range.to, easedProgress());
        }

        Tween::CompleteSubscription Tween::watchComplete(
            CompleteSubscription::EmptyCallback    inNext,
            CompleteSubscription::ErrorCallback    inError,
            CompleteSubscription::CompleteCallback inComplete
        )
        {
            return m_onComplete.subscribe(inNext, inError, inComplete);
        }

        bool Tween::hasFlags(TweenFlags inFlag) const
        {
            return has(m_flags, inFlag);
        }

        void Tween::setFlags(TweenFlags inFlag, bool bInIsEnabled)
        {
            if (bInIsEnabled)
            {
                m_flags |= inFlag;

                return;
            }

            m_flags &= ~inFlag;
        }

        void Tween::finish()
        {
            if (hasFlags(TweenFlags::Finished))
            {
                return;
            }

            m_status = Status::Stopped;

            setFlags(TweenFlags::Finished, true);

            m_onComplete.next();
        }

        float Tween::easedProgress() const
        {
            return m_easing.evaluate(getProgress());
        }
    }
}
