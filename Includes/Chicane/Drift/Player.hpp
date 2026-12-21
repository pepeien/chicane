#pragma once

#include <vector>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Direction.hpp"
#include "Chicane/Drift/Player/Fill.hpp"
#include "Chicane/Drift/Player/Flags.hpp"
#include "Chicane/Drift/Player/Timing.hpp"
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
            // Status
            bool isPlaying() const;
            bool isPaused() const;
            bool isStopped() const;
            bool isWaiting() const;
            bool isFinished() const;
            Status getStatus() const;
            PlayerFlags getFlags() const;

            // Fill
            bool fillsBackwards() const;
            bool fillsForwards() const;
            PlayerFill getFill() const;
            void setFillBackwards(bool bInShouldFillBackwards);
            void setFillForwards(bool bInShouldFillForwards);

            // Lifecycle
            void play();
            void pause();
            void stop();
            void reset();
            void tick(float inDeltaTime);

            // Clip
            void setClip(const Clip& inValue);
            const Clip& getClip() const;

            // Settings
            void setSpeed(float inValue);
            float getSpeed() const;
            void setDelay(float inValue);
            float getDelay() const;
            void setDirection(Direction inValue);
            Direction getDirection() const;

            // Sample
            float getElapsed() const;
            float getProgress() const;
            std::vector<float> sample(const String& inTrack) const;

            // Event
            CompleteSubscription watchComplete(
                CompleteSubscription::EmptyCallback    inNext,
                CompleteSubscription::ErrorCallback    inError    = nullptr,
                CompleteSubscription::CompleteCallback inComplete = nullptr
            );

        private:
            // Status
            bool hasFlags(PlayerFlags inFlag) const;
            void setFlags(PlayerFlags inFlag, bool bInIsEnabled);

            // Fill
            bool hasFill(PlayerFill inFlag) const;
            void setFill(PlayerFill inFlag, bool bInIsEnabled);

            // Lifecycle
            void finish();

            // Sample
            float playbackTime() const;

        private:
            // Status
            Status             m_status;

            // Flags
            PlayerFlags        m_flags;

            // Clip
            Clip               m_clip;

            // Timing
            PlayerTiming       m_timing;

            // Direction
            Direction          m_direction;

            // Fill
            PlayerFill         m_fill;

            // Event
            CompleteObservable m_onComplete;
        };
    }
}
