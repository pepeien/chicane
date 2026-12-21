// .bmsh
// <Asset version="1" id="Wand">
//     <Group id="Body">
//         <Model source="Assets/Engine/Models/Shape/Cube.bmdl">Body</Model>
//         <Material source="Assets/Engine/Materials/Color/Gray.bmat">Color_Gray</Material>
//     </Group>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Asset/Reference.hpp"
#include "Chicane/Box/Mesh/Group.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Mesh : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bmsh";

            // Tag
            static constexpr inline const char* TAG = "Mesh";

            // Values
            static constexpr inline const char* DEFAULT_SOURCE = "Assets/Engine/Meshes/Shape/Cube.bmsh";
            static constexpr inline const char* SPHERE_SOURCE  = "Assets/Engine/Meshes/Shape/Sphere.bmsh";

        public:
            Mesh(const FileSystem::Path& inFilepath);

            virtual ~Mesh() = default;

        public:
            // Status
            bool hasSkeleton() const;
            bool hasAnimation(const FileSystem::Path& inSource) const;

            // Group
            const std::vector<MeshGroup>& getGroups() const;
            void setGroups(const std::vector<MeshGroup>& inGroups);
            void appendGroup(const MeshGroup& inGroup);
            void updateGroup(const MeshGroup& inGroup);

            // Skeleton
            const AssetReference& getSkeleton() const;
            void setSkeleton(const FileSystem::Path& inSource);
            void setSkeleton(const AssetReference& inValue);

            // Animation
            const std::vector<AssetReference>& getAnimations() const;
            void setAnimations(const std::vector<AssetReference>& inAnimations);
            void appendAnimation(const FileSystem::Path& inSource);
            void appendAnimation(const AssetReference& inValue);

        private:
            // Fetch
            void fetchGroups();
            void fetchSkeleton();
            void fetchAnimations();

            // Write
            void writeSkeleton();
            void writeAnimations();

        private:
            // Skeleton
            AssetReference              m_skeleton;

            // Animation
            std::vector<AssetReference> m_animations;

            // Group
            std::vector<MeshGroup>      m_groups;
        };
    }
}
