#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Box.hpp"

#include "Chicane/Core/Math/Transform.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX SkeletonBone
        {
        public:
            using List = std::vector<SkeletonBone>;

        public:
            static constexpr inline const char* TAG                        = "Bone";
            static constexpr inline const char* ID_ATTRIBUTE_NAME          = "id";
            static constexpr inline const char* TRANSLATION_ATTRIBUTE_NAME = "translation";
            static constexpr inline const char* ROTATION_ATTRIBUTE_NAME    = "rotation";
            static constexpr inline const char* SCALE_ATTRIBUTE_NAME       = "scale";

        public:
            SkeletonBone();

        public:
            void setFrom(const XmlNode& inNode);
            void saveTo(XmlNode& outNode) const;

        public:
            String    id;
            Transform transform;
            List      children;
        };
    }
}
