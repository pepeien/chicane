#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "Chicane/Box/Animation.hpp"
#include "Chicane/Box/Mesh.hpp"
#include "Chicane/Box/Skeleton.hpp"

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Texture/Material.hpp"

#include "Chicane/Drift/Queue.hpp"

#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command/Mesh.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Flag.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Component.hpp"
#include "Chicane/Runtime/Scene/Component/Mesh/Rendering.hpp"

namespace Chicane
{
    CH_TYPE(Manual, Group = "Component | Mesh")
    class CHICANE_RUNTIME CMesh : public Component
    {
    public:
        static constexpr inline const char* TAG_ID = "CMesh";

    public:
        CH_CONSTRUCTOR()
        CMesh();

    protected:
        void onLoad() override;
        void onAttachment(Object* inRoot) override;
        void onTick(float inDeltaTime) override;
        void onPropertyEdited(const String& inName) override;

    public:
        bool isDrawable() const;
        bool isVisibleTo(const Object* inView) const;

        CH_FUNCTION()
        bool hasMesh() const;

        CH_FUNCTION()
        void setMesh(const FileSystem::Path& inFilePath);

        const Box::Mesh* getMesh() const;

        bool hasSkeleton() const;
        const Box::Skeleton* getSkeleton() const;
        void appendDebugWireframe(
            Vertex::List&                          outLines,
            Renderer::DrawPoly3DCommandMesh::List& outMeshes,
            const Renderer::Draw::Reference&       inSphereReference,
            const Vec4&                            inColor
        ) const;

        const std::vector<const Box::Animation*>& getAnimations() const;
        bool hasAnimation(const String& inId) const;
        const Box::Animation* getAnimation(const String& inId) const;
        void addAnimation(const FileSystem::Path& inFilePath);
        void removeAnimation(const String& inId);
        void clearAnimations();

        CH_FUNCTION()
        void playAnimation(const String& inId);

        CH_FUNCTION()
        void queueAnimation(const String& inId);

        CH_FUNCTION()
        void stopAnimation();

        CH_FUNCTION()
        bool isPlayingAnimation() const;

        CH_FUNCTION()
        const String& getPlayingAnimation() const;

        Mat4 getGroupMatrix(const Box::MeshGroup& inGroup) const;
        void appendDrawMeshes(Renderer::DrawPoly3DCommandMesh::List& outMeshes) const;

        Renderer::DrawPoly3DFlag getFlags() const;
        void setFlags(Renderer::DrawPoly3DFlag inValue);

        bool canCastShadows() const;

        CH_FUNCTION()
        void setCanCastShadows(bool bInCanCastShadows);

        bool isLit() const;

        CH_FUNCTION()
        void setIsLit(bool bInIsLit);

        bool isForeground() const;
        void setIsForeground(bool bInIsForeground);

        bool isOutlined() const;
        void setIsOutlined(bool bInIsOutlined);

        float getEmissiveStrength() const;
        void setEmissiveStrength(float inValue);

        void evaluatePose();

    protected:
        struct DrawGroup
        {
            Renderer::Draw::Reference                                     model            = {};
            std::array<Renderer::Draw::Reference, TEXTURE_MATERIAL_COUNT> textures         = {};
            Mat4                                                          local            = Mat4::One;
            std::int32_t                                                  boneIndex        = -1;
            float                                                         emissiveStrength = 1.0f;
            float                                                         tileSize         = 0.0f;
        };

        void generateBounds();
        void bindSkeleton();
        void rebuildDrawGroups();
        String resolveAnimationId(const String& inId) const;
        std::int32_t findBoundBone(const Box::MeshGroup& inGroup) const;
        Mat4 getGroupMatrix(const DrawGroup& inGroup) const;

        void setFlag(Renderer::DrawPoly3DFlag inFlag, bool bInIsEnabled);

    public:
        CH_FIELD()
        FileSystem::Path mesh;

        CH_FIELD()
        MeshRendering rendering;

    protected:
        Renderer::DrawPoly3DFlag                          m_flags;
        float                                             m_emissiveStrength;

        const Box::Mesh*                                  m_asset;
        const Box::Skeleton*                              m_skeleton;

        std::vector<const Box::Animation*>                m_animations;
        std::unordered_map<String, const Box::Animation*> m_animationById;
        Drift::Queue                                      m_queue;
        std::vector<Mat4>                                 m_bones;
        std::vector<Mat4>                                 m_skins;
        std::vector<DrawGroup>                            m_drawGroups;
    };
}
