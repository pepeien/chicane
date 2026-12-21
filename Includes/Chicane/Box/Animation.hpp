// .bani
// <Asset version="1" id="Walk">
//     <Skeleton source="Assets/Character.bskl">Character</Skeleton>
//     <Clip duration="1" loop="Repeat">
//         <Track name="Hips">
//             <Keyframe time="0" translation="0,0,0" rotation="0,0,0" scale="1,1,1"/>
//         </Track>
//     </Clip>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Animation/Clip.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Asset/Reference.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Animation : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bani";

            // Tag
            static constexpr inline const char* TAG = "Animation";

            // Attributes
            static constexpr inline const char* TRANSLATION_ATTRIBUTE_NAME = "translation";
            static constexpr inline const char* ROTATION_ATTRIBUTE_NAME    = "rotation";
            static constexpr inline const char* SCALE_ATTRIBUTE_NAME       = "scale";

        public:
            Animation(const FileSystem::Path& inFilepath);

            virtual ~Animation() = default;

        public:
            // Status
            bool hasSkeleton() const;

            // Skeleton
            const AssetReference& getSkeleton() const;
            void setSkeleton(const FileSystem::Path& inSource);
            void setSkeleton(const AssetReference& inValue);

            // Clip
            const AnimationClip& getClip() const;
            void setClip(const AnimationClip& inClip);

        private:
            // Fetch
            void fetchSkeleton();
            void fetchClip();

            // Write
            void writeSkeleton();
            void writeClip();

        private:
            // Skeleton
            AssetReference m_skeleton;

            // Clip
            AnimationClip  m_clip;
        };
    }
}
