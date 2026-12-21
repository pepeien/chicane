#pragma once

#include <vector>

#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Time.hpp"

#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Easing/Curve.hpp"
#include "Chicane/Drift/Keyframe.hpp"

namespace Chicane
{
    namespace Drift
    {
        struct CHICANE_DRIFT Track
        {
        public:
            using List = std::vector<Track>;

        public:
            Track();
            Track(const String& inName);

        public:
            // Keyframe
            void addKeyframe(const Keyframe& inValue);
            void addKeyframe(const Time& inTime, const std::vector<float>& inValue);
            void addKeyframe(const Time& inTime, const std::vector<float>& inValue, const EasingCurve& inEasing);

            // Sample
            std::vector<float> sample(const Time& inTime) const;

        public:
            // Properties
            String         name;

            // Keyframe
            Keyframe::List keyframes;
        };
    }
}
