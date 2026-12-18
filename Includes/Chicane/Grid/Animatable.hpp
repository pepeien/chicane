#pragma once

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Transformable/2D.hpp"

#include "Chicane/Drift/Clip.hpp"

#include "Chicane/Grid.hpp"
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

        protected:
            inline virtual bool canPlayAnimation() const { return true; }
            inline virtual const StyleKeyframe::List* findKeyframes(const String& inName) const { return nullptr; }
            inline virtual Drift::Clip makeAnimationClip(const StyleKeyframe::List& inKeyframes) const { return {}; }

        public:
            void replayAnimation();

        protected:
            void tickAnimation(Style& outStyle, float inDeltaTime);

        protected:
            bool          m_bIsAnimationReady;
            bool          m_bIsReplayingAnimation;
            StyleAnimator m_animator;
            String        m_animationClip;
            String        m_lastTransformRaw;
            String        m_lastTranslateRaw;
            float         m_animationDelta;
        };
    }
}
