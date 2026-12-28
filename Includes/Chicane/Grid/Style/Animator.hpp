#pragma once

#include <array>
#include <bitset>
#include <cstddef>
#include <vector>

#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Easing/Curve.hpp"
#include "Chicane/Drift/Player.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/Animator/Flags.hpp"
#include "Chicane/Grid/Style/Animator/Track.hpp"
#include "Chicane/Grid/Style/Animator/Tween.hpp"
#include "Chicane/Grid/Style/Property/Dirty.hpp"
#include "Chicane/Grid/Style/Property/Id.hpp"
#include "Chicane/Grid/Style/Property/Table.hpp"

namespace Chicane
{
    namespace Grid
    {
        class CHICANE_GRID StyleAnimator
        {
        public:
            using Mask  = std::bitset<StylePropertyTable::COUNT>;
            using Slots = std::array<std::size_t, StylePropertyTable::COUNT>;

        public:
            static constexpr inline const std::size_t INVALID_SLOT = static_cast<std::size_t>(-1);

        public:
            StyleAnimator();

        public:
            // Status
            bool hasTween(StylePropertyId inId) const;
            bool hasPlayer() const;
            bool isIdle() const;

            // Lifecycle
            void tick(float inDeltaTime);
            void pruneFinished();
            void stop();

            // Tween
            bool readTween(StylePropertyId inId, float* outValues) const;
            void tween(
                StylePropertyId           inId,
                const float*              inFrom,
                const float*              inTo,
                float                     inDuration,
                float                     inDelay,
                const Drift::EasingCurve& inEasing
            );
            void stopTween(StylePropertyId inId);
            void stopTweens();
            const std::vector<StyleAnimatorTween>& getTweens() const;

            // Player
            void play(const Drift::Clip& inClip);
            Drift::Player* getPlayer();
            const Drift::Player* getPlayer() const;
            void stopPlayer();
            const std::vector<StyleAnimatorTrack>& getPlayerTracks() const;

            // Dirty
            StylePropertyDirty getDirty() const;

        private:
            // Dirty
            void refreshDirty();

        private:
            // Flags
            StyleAnimatorFlags              m_flags;

            // Tween
            Mask                            m_active;
            Slots                           m_slots;
            std::vector<StyleAnimatorTween> m_tweens;

            // Player
            Drift::Player                   m_player;
            std::vector<StyleAnimatorTrack> m_playerTracks;

            // Dirty
            StylePropertyDirty              m_dirty;
        };
    }
}
