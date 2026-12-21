#pragma once

#include <vector>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"

#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Easing/Curve.hpp"
#include "Chicane/Drift/Loop.hpp"
#include "Chicane/Drift/Status.hpp"
#include "Chicane/Drift/Tween/Flags.hpp"
#include "Chicane/Drift/Tween/Range.hpp"
#include "Chicane/Drift/Tween/Timing.hpp"

namespace Chicane
{
    namespace Drift
    {
        struct CHICANE_DRIFT Tween
        {
        public:
            using CompleteObservable   = EventObservable<>;
            using CompleteSubscription = EventSubscription<>;

        public:
            Tween();

        public:
            // Status
            bool isPlaying() const;
            bool isPaused() const;
            bool isStopped() const;
            bool isFinished() const;
            bool hasStarted() const;
            Status getStatus() const;
            TweenFlags getFlags() const;

            // Lifecycle
            void play();
            void pause();
            void stop();
            void reset();
            void tick(float inDeltaTime);

            // Range
            void setFrom(const std::vector<float>& inValue);
            const std::vector<float>& getFrom() const;
            void setTo(const std::vector<float>& inValue);
            const std::vector<float>& getTo() const;

            // Settings
            void setDuration(float inValue);
            float getDuration() const;
            void setDelay(float inValue);
            float getDelay() const;
            void setSpeed(float inValue);
            float getSpeed() const;
            void setLoop(Loop inValue);
            Loop getLoop() const;
            void setEasing(const EasingCurve& inValue);
            const EasingCurve& getEasing() const;

            // Sample
            float getElapsed() const;
            float getProgress() const;
            std::vector<float> getValue() const;

            // Event
            CompleteSubscription watchComplete(
                CompleteSubscription::EmptyCallback    inNext,
                CompleteSubscription::ErrorCallback    inError    = nullptr,
                CompleteSubscription::CompleteCallback inComplete = nullptr
            );

        private:
            // Status
            bool hasFlags(TweenFlags inFlag) const;
            void setFlags(TweenFlags inFlag, bool bInIsEnabled);

            // Lifecycle
            void finish();

            // Sample
            float easedProgress() const;

        private:
            // Status
            Status             m_status;

            // Flags
            TweenFlags         m_flags;

            // Range
            TweenRange         m_range;

            // Timing
            TweenTiming        m_timing;

            // Loop
            Loop               m_loop;

            // Easing
            EasingCurve        m_easing;

            // Event
            CompleteObservable m_onComplete;
        };
    }
}
