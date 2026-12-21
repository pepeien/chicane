// .bskl
// <Asset version="1" id="Character">
//     <Bone id="Hips" translation="0,0,1" rotation="0,0,0" scale="1,1,1">
//         <Bone id="Spine"/>
//     </Bone>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Skeleton/Bone.hpp"
#include "Chicane/Box/Skeleton/Bone/Entry.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Skeleton : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bskl";

            // Tag
            static constexpr inline const char* TAG = "Skeleton";

        public:
            Skeleton(const FileSystem::Path& inFilepath);

            virtual ~Skeleton() = default;

        public:
            // Status
            bool hasBone(const String& inId) const;

            // Bone
            const SkeletonBone::List& getBones() const;
            void setBones(const SkeletonBone::List& inBones);
            const SkeletonBone* getBone(const String& inId) const;
            std::int32_t findIndex(const String& inId) const;

            // Entry
            const SkeletonBoneEntry::List& getEntries() const;

        private:
            // Fetch
            void fetchBones();
            void rebuildEntries();
            void writeBones();

        private:
            // Bone
            SkeletonBone::List      m_bones;

            // Entry
            SkeletonBoneEntry::List m_entries;
        };
    }
}
