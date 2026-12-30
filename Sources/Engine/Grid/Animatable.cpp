#include "Chicane/Grid/Animatable.reflected.hpp"

#include <array>
#include <cmath>

#include "Chicane/Drift/Direction.hpp"

#include "Chicane/Grid/Size.hpp"

namespace Chicane
{
    namespace Grid
    {
        static bool areNear(const float* inLeft, const float* inRight, std::uint8_t inArity)
        {
            for (std::uint8_t i = 0; i < inArity; i++)
            {
                if (std::fabs(inLeft[i] - inRight[i]) > 0.001f)
                {
                    return false;
                }
            }

            return true;
        }

        Animatable::Animatable()
            : Transformable2D(),
              m_animationFlags(AnimatableFlags::None),
              m_animator(),
              m_animationClip(String::sEmpty()),
              m_lastTransformRaw(String::sEmpty()),
              m_lastTranslateRaw(String::sEmpty()),
              m_animationDelta(0.0f)
        {}

        void Animatable::replayAnimation()
        {
            m_animator.stopPlayer();

            m_animationClip = String::sEmpty();
            m_animationFlags |= AnimatableFlags::ReplayingAnimation;
        }

        void Animatable::tickAnimation(Style& outStyle, float inDeltaTime)
        {
            auto rememberResolved = [&outStyle, this]()
            {
                m_lastTransformRaw = outStyle.transform.getRaw();
                m_lastTranslateRaw = outStyle.translate.getRaw();
            };

            if (!has(m_animationFlags, AnimatableFlags::AnimationReady))
            {
                outStyle.snapshot();

                m_animationFlags |= AnimatableFlags::AnimationReady;

                rememberResolved();

                return;
            }

            if (!canPlayAnimation() && !has(m_animationFlags, AnimatableFlags::ReplayingAnimation) &&
                !m_animator.hasPlayer())
            {
                m_animator.stop();

                m_animationClip = "";

                outStyle.snapshot();
                rememberResolved();

                return;
            }

            m_animationFlags &= ~AnimatableFlags::ReplayingAnimation;

            const StyleAnimatedValues& visual     = outStyle.getSnapshotValues();
            const StyleAnimatedMask&   visualMask = outStyle.getSnapshotMask();

            std::array<float, MAX_PROPERTY_ARITY> target = {};

            for (std::size_t i = 0; i < StylePropertyTable::COUNT; i++)
            {
                const StylePropertyId id = static_cast<StylePropertyId>(i);

                if (!outStyle.readAnimated(id, target.data()))
                {
                    m_animator.stopTween(id);

                    continue;
                }

                const StyleTransition* transition = outStyle.findTransition(id);

                if (!transition || transition->duration <= 0.0f)
                {
                    m_animator.stopTween(id);

                    continue;
                }

                const std::uint8_t arity = StylePropertyTable::sGet(id).arity;
                const float*       from =
                    visualMask.test(i) ? (visual.data() + StylePropertyTable::sOffset(id)) : target.data();

                if (areNear(from, target.data(), arity))
                {
                    continue;
                }

                const bool bHasPercentBasis =
                    (id == StylePropertyId::Transform && outStyle.transform.getRaw().contains(Size::PERCENTAGE_UNIT) &&
                     outStyle.transform.getRaw().equals(m_lastTransformRaw)) ||
                    (id == StylePropertyId::Translate && outStyle.translate.getRaw().contains(Size::PERCENTAGE_UNIT) &&
                     outStyle.translate.getRaw().equals(m_lastTranslateRaw));

                if (bHasPercentBasis && !m_animator.hasTween(id))
                {
                    continue;
                }

                m_animator.tween(id, from, target.data(), transition->duration, transition->delay, transition->easing);
            }

            const String animationName = outStyle.animation.name.trim();

            {
                Drift::Player* player = m_animator.getPlayer();

                const bool bAnimationNameEmptyOrNone =
                    static_cast<bool>(animationName.isEmpty() || animationName.equals(Style::ANIMATION_NAME_NONE));

                if (bAnimationNameEmptyOrNone)
                {
                    m_animator.stopPlayer();

                    m_animationClip = "";
                }

                const bool bAnimationClipMatchesAnimationNameOrNoPlayer =
                    !bAnimationNameEmptyOrNone && (!m_animationClip.equals(animationName) || !m_animator.hasPlayer());

                if (bAnimationClipMatchesAnimationNameOrNoPlayer)
                {
                    const StyleKeyframe::List* frames = findKeyframes(animationName);

                    if (frames && !frames->empty() && outStyle.animation.duration > 0.0f)
                    {
                        m_animator.play(makeAnimationClip(*frames));

                        if (Drift::Player* player = m_animator.getPlayer())
                        {
                            player->setDelay(outStyle.animation.delay);
                            player->setDirection(
                                has(outStyle.animation.flags, StyleAnimationFlags::Reverse) ? Drift::Direction::Reverse
                                                                                            : Drift::Direction::Forward
                            );
                            player->setFillForwards(has(outStyle.animation.flags, StyleAnimationFlags::FillForwards));
                            player->setFillBackwards(has(outStyle.animation.flags, StyleAnimationFlags::FillBackwards));

                            if (has(outStyle.animation.flags, StyleAnimationFlags::Paused))
                            {
                                player->pause();
                            }
                        }

                        m_animationClip = animationName;
                    }
                }

                const bool bHasPlayer =
                    !bAnimationNameEmptyOrNone && !bAnimationClipMatchesAnimationNameOrNoPlayer && (player);

                if (bHasPlayer)
                {
                    const bool bPaused2 = has(outStyle.animation.flags, StyleAnimationFlags::Paused);

                    if (bPaused2)
                    {
                        player->pause();
                    }

                    const bool bPaused = !bPaused2 && (player->isPaused());

                    if (bPaused)
                    {
                        player->play();
                    }
                }
            }

            m_animator.tick(inDeltaTime);

            std::array<float, MAX_PROPERTY_ARITY> sampled = {};

            for (const StyleAnimatorTween& entry : m_animator.getTweens())
            {
                if (m_animator.readTween(entry.id, sampled.data()))
                {
                    outStyle.writeAnimated(entry.id, sampled.data());
                }
            }

            if (const Drift::Player* player = m_animator.getPlayer())
            {
                const bool bIsWaiting = player->isWaiting();
                const bool bIsActive  = player->isPlaying() || player->isPaused();
                const bool bIsFilled  = player->isFinished() && player->fillsForwards();
                const bool bIsBack    = bIsWaiting && player->fillsBackwards();

                if ((!bIsWaiting && (bIsActive || bIsFilled)) || bIsBack)
                {
                    for (const StyleAnimatorTrack& track : m_animator.getPlayerTracks())
                    {
                        const std::vector<float> value = player->sample(track.name);
                        const std::uint8_t       arity = StylePropertyTable::sGet(track.id).arity;

                        if (value.size() < static_cast<std::size_t>(arity))
                        {
                            continue;
                        }

                        outStyle.writeAnimated(track.id, value.data());
                    }
                }
            }

            m_animator.pruneFinished();

            outStyle.snapshot();
            rememberResolved();
        }
    }
}
