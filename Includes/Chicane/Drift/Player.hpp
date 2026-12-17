#pragma once

#include <vector>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Direction.hpp"
#include "Chicane/Drift/Status.hpp"

namespace Chicane
{
    namespace Drift
    {
        struct CHICANE_DRIFT Player
        {
        public:
            using CompleteObservable   = EventObservable<>;
            using CompleteSubscription = EventSubscription<>;

        public:
            Player();

        public:
            bool isPlaying() const;
            bool isPaused() const;
            bool isStopped() const;
            bool isWaiting() const;
            bool isFinished() const;
            bool fillsBackwards() const;
            bool fillsForwards() const;
            void play();
            void pause();
            void stop();
            void reset();
            void tick(float inDeltaTime);
            Status getStatus() const;
            void setClip(const Clip& inValue);
            const Clip& getClip() const;
            void setSpeed(float inValue);
            float getSpeed() const;
            void setDelay(float inValue);
            float getDelay() const;
            void setDirection(Direction inValue);
            Direction getDirection() const;
            void setFillBackwards(bool bInShouldFillBackwards);
            void setFillForwards(bool bInShouldFillForwards);
            float getElapsed() const;
            float getProgress() const;
            std::vector<float> sample(const String& inTrack) const;
            CompleteSubscription watchComplete(
                CompleteSubscription::EmptyCallback    inNext,
                CompleteSubscription::ErrorCallback    inError    = nullptr,
                CompleteSubscription::CompleteCallback inComplete = nullptr
            );

        private:
            void finish();
            float playbackTime() const;

        private:
            bool               m_bShouldFillBackwards;
            bool               m_bShouldFillForwards;
            bool               m_bIsFinished;
            Clip               m_clip;
            float              m_elapsed;
            float              m_delay;
            float              m_remainingDelay;
            float              m_speed;
            int                m_iteration;
            Direction          m_direction;
            Status             m_status;
            CompleteObservable m_onComplete;
        };
    }
}
