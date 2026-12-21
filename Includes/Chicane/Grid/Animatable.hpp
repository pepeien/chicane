#pragma once

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Transformable/2D.hpp"

#include "Chicane/Drift/Clip.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Animatable/Flags.hpp"
#include "Chicane/Grid/Style.hpp"
#include "Chicane/Grid/Style/Animator.hpp"
#include "Chicane/Grid/Style/Keyframe.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_TYPE(Manual)
        class CHICANE_GRID Animatable : public Transformable2D
        {
        public:
            static constexpr inline const std::size_t MAX_PROPERTY_ARITY = 5;

        public:
            Animatable();

        public:
            // Lifecycle
            void replayAnimation();

        protected:
            // Status
            inline virtual bool canPlayAnimation() const { return true; }

            // Keyframe
            inline virtual const StyleKeyframe::List* findKeyframes(const String& inName) const { return nullptr; }

            // Clip
            inline virtual Drift::Clip makeAnimationClip(const StyleKeyframe::List& inKeyframes) const { return {}; }

            // Lifecycle
            void tickAnimation(Style& outStyle, float inDeltaTime);

        protected:
            // Flags
            AnimatableFlags m_animationFlags;

            // Animator
            StyleAnimator   m_animator;
            String          m_animationClip;

            // Cache
            String          m_lastTransformRaw;
            String          m_lastTranslateRaw;
            float           m_animationDelta;
        };
    }
}
