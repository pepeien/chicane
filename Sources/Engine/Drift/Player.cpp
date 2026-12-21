#include "Chicane/Drift/Player.hpp"

#include <algorithm>
#include <cmath>

#include "Chicane/Core/Time.hpp"

namespace Chicane
{
    namespace Drift
    {
        Player::Player()
            : m_status(Status::Stopped),
              m_flags(PlayerFlags::None),
              m_clip(),
              m_timing(),
              m_direction(Direction::Forward),
              m_fill(PlayerFill::None),
              m_onComplete()
        {}

        void Player::play()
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

            setFlags(PlayerFlags::Finished, false);
        }

        void Player::pause()
        {
            if (m_status != Status::Playing)
            {
                return;
            }

            m_status = Status::Paused;
        }

        void Player::stop()
        {
            m_status = Status::Stopped;

            reset();
        }

        void Player::reset()
        {
            m_timing.elapsed        = 0.0f;
            m_timing.remainingDelay = std::max(0.0f, m_timing.delay);
            m_timing.iteration      = 0;

            setFlags(PlayerFlags::Finished, false);
        }

        void Player::tick(float inDeltaTime)
        {
            if (m_status != Status::Playing)
            {
                return;
            }

            const float step = inDeltaTime * std::max(0.0f, m_timing.speed);

            const bool bRemainingDelayPositive = static_cast<bool>(m_timing.remainingDelay > 0.0f);

            if (bRemainingDelayPositive)
            {
                m_timing.remainingDelay -= step;

                if (m_timing.remainingDelay > 0.0f)
                {
                    return;
                }

                m_timing.elapsed        = -m_timing.remainingDelay;
                m_timing.remainingDelay = 0.0f;
            }

            if (!bRemainingDelayPositive)
            {
                m_timing.elapsed += step;
            }

            const float duration = std::max(0.0f, m_clip.duration.miliseconds());

            if (duration <= 0.0f)
            {
                finish();

                return;
            }

            while (m_timing.elapsed >= duration)
            {
                m_timing.iteration++;

                const bool bIsOnce     = m_clip.loop == Loop::Once;
                const bool bIsFinite   = m_clip.iterations > 1;
                const bool bShouldStop = bIsOnce || (bIsFinite && m_timing.iteration >= m_clip.iterations);

                if (bShouldStop)
                {
                    m_timing.elapsed = duration;

                    finish();

                    return;
                }

                if (m_clip.loop == Loop::PingPong)
                {
                    m_direction = m_direction == Direction::Forward ? Direction::Reverse : Direction::Forward;
                }

                m_timing.elapsed -= duration;
            }
        }

        bool Player::isPlaying() const
        {
            return m_status == Status::Playing;
        }

        bool Player::isPaused() const
        {
            return m_status == Status::Paused;
        }

        bool Player::isStopped() const
        {
            return m_status == Status::Stopped;
        }

        bool Player::isWaiting() const
        {
            return m_timing.remainingDelay > 0.0f;
        }

        bool Player::isFinished() const
        {
            return hasFlags(PlayerFlags::Finished);
        }

        Status Player::getStatus() const
        {
            return m_status;
        }

        PlayerFlags Player::getFlags() const
        {
            return m_flags;
        }

        void Player::setClip(const Clip& inValue)
        {
            m_clip = inValue;

            if (m_clip.loop == Loop::PingPong)
            {
                m_direction = Direction::Forward;
            }
        }

        const Clip& Player::getClip() const
        {
            return m_clip;
        }

        void Player::setSpeed(float inValue)
        {
            m_timing.speed = std::max(0.0f, inValue);
        }

        float Player::getSpeed() const
        {
            return m_timing.speed;
        }

        void Player::setDelay(float inValue)
        {
            m_timing.delay          = std::max(0.0f, inValue);
            m_timing.remainingDelay = m_timing.delay;
        }

        float Player::getDelay() const
        {
            return m_timing.delay;
        }

        void Player::setDirection(Direction inValue)
        {
            m_direction = inValue;
        }

        Direction Player::getDirection() const
        {
            return m_direction;
        }

        void Player::setFillBackwards(bool bInShouldFillBackwards)
        {
            setFill(PlayerFill::Backwards, bInShouldFillBackwards);
        }

        bool Player::fillsBackwards() const
        {
            return hasFill(PlayerFill::Backwards);
        }

        void Player::setFillForwards(bool bInShouldFillForwards)
        {
            setFill(PlayerFill::Forwards, bInShouldFillForwards);
        }

        bool Player::fillsForwards() const
        {
            return hasFill(PlayerFill::Forwards);
        }

        PlayerFill Player::getFill() const
        {
            return m_fill;
        }

        float Player::getElapsed() const
        {
            return m_timing.elapsed;
        }

        float Player::getProgress() const
        {
            if (m_clip.duration.miliseconds() <= 0.0f)
            {
                return 1.0f;
            }

            return std::clamp(playbackTime() / m_clip.duration.miliseconds(), 0.0f, 1.0f);
        }

        std::vector<float> Player::sample(const String& inTrack) const
        {
            const Track* track = m_clip.getTrack(inTrack);

            if (!track)
            {
                return {};
            }

            return track->sample(Time::sFromMilliseconds(playbackTime()));
        }

        Player::CompleteSubscription Player::watchComplete(
            CompleteSubscription::EmptyCallback    inNext,
            CompleteSubscription::ErrorCallback    inError,
            CompleteSubscription::CompleteCallback inComplete
        )
        {
            return m_onComplete.subscribe(inNext, inError, inComplete);
        }

        bool Player::hasFlags(PlayerFlags inFlag) const
        {
            return has(m_flags, inFlag);
        }

        void Player::setFlags(PlayerFlags inFlag, bool bInIsEnabled)
        {
            if (bInIsEnabled)
            {
                m_flags |= inFlag;

                return;
            }

            m_flags &= ~inFlag;
        }

        bool Player::hasFill(PlayerFill inFlag) const
        {
            return has(m_fill, inFlag);
        }

        void Player::setFill(PlayerFill inFlag, bool bInIsEnabled)
        {
            if (bInIsEnabled)
            {
                m_fill |= inFlag;

                return;
            }

            m_fill &= ~inFlag;
        }

        void Player::finish()
        {
            if (hasFlags(PlayerFlags::Finished))
            {
                return;
            }

            m_status = Status::Stopped;

            setFlags(PlayerFlags::Finished, true);

            m_onComplete.next();
        }

        float Player::playbackTime() const
        {
            const float duration = std::max(0.0f, m_clip.duration.miliseconds());

            if (isWaiting())
            {
                return fillsBackwards() ? (m_direction == Direction::Reverse ? duration : 0.0f) : 0.0f;
            }

            const float elapsed = std::clamp(m_timing.elapsed, 0.0f, duration);

            if (m_direction == Direction::Reverse)
            {
                return duration - elapsed;
            }

            return elapsed;
        }
    }
}
