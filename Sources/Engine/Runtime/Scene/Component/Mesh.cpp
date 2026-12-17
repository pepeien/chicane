#include "Chicane/Runtime/Scene/Component/Mesh.reflected.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Box/Animation.hpp"
#include "Chicane/Box/Animation/Clip.hpp"
#include "Chicane/Box/Animation/Keyframe.hpp"
#include "Chicane/Box/Animation/Loop.hpp"
#include "Chicane/Box/Animation/Track.hpp"
#include "Chicane/Box/Material.hpp"
#include "Chicane/Box/Model.hpp"
#include "Chicane/Box/Skeleton.hpp"
#include "Chicane/Box/Texture.hpp"
#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Math/Quat/QuatFloat.hpp"
#include "Chicane/Core/Math/Transform.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Easing/Curve.hpp"
#include "Chicane/Drift/Loop.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command/Mesh.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Flag.hpp"
#include "Chicane/Renderer/Debug.hpp"

#include "Chicane/Runtime/Scene/Actor.hpp"

namespace Chicane
{
    static std::vector<float> packTransform(const Transform& inTransform)
    {
        const Vec3&      translation = inTransform.getTranslation();
        const QuatFloat& rotation    = inTransform.getRotation().get();
        const Vec3&      scale       = inTransform.getScale();

        return {translation.x,
                translation.y,
                translation.z,
                rotation.w,
                rotation.x,
                rotation.y,
                rotation.z,
                scale.x,
                scale.y,
                scale.z};
    }

    static void alignPackedRotation(std::vector<float>& ioValue, const QuatFloat& inPrevious)
    {
        if (ioValue.size() < 7)
        {
            return;
        }

        const QuatFloat current(ioValue.at(3), ioValue.at(4), ioValue.at(5), ioValue.at(6));
        const float     align = inPrevious.dot(current);
        if (align >= 0.0f)
        {
            return;
        }

        ioValue.at(3) = -ioValue.at(3);
        ioValue.at(4) = -ioValue.at(4);
        ioValue.at(5) = -ioValue.at(5);
        ioValue.at(6) = -ioValue.at(6);
    }

    static Transform unpackTransform(const std::vector<float>& inValue, const Transform& inFallback)
    {
        if (inValue.size() < 9)
        {
            return inFallback;
        }

        Transform transform;
        transform.setTranslation(Vec3(inValue.at(0), inValue.at(1), inValue.at(2)));
        const bool bValueAtLeast10 = static_cast<bool>(inValue.size() >= 10);

        if (bValueAtLeast10)
        {
            const QuatFloat rotation(inValue.at(3), inValue.at(4), inValue.at(5), inValue.at(6));
            transform.setRotation(rotation.normalize());
            transform.setScale(Vec3(inValue.at(7), inValue.at(8), inValue.at(9)));
        }

        if (!bValueAtLeast10)
        {
            transform.setRotation(Vec3(inValue.at(3), inValue.at(4), inValue.at(5)));
            transform.setScale(Vec3(inValue.at(6), inValue.at(7), inValue.at(8)));
        }

        return transform;
    }

    static Drift::Loop toDriftLoop(Box::AnimationLoop inValue)
    {
        switch (inValue)
        {
        case Box::AnimationLoop::Repeat:
            return Drift::Loop::Repeat;

        case Box::AnimationLoop::PingPong:
            return Drift::Loop::PingPong;

        default:
            return Drift::Loop::Once;
        }
    }

    static Drift::Clip toDriftClip(const Box::AnimationClip& inClip)
    {
        Drift::Clip clip(inClip.name);
        clip.duration   = inClip.duration;
        clip.loop       = toDriftLoop(inClip.loop);
        clip.iterations = inClip.iterations;

        for (const Box::AnimationTrack& track : inClip.tracks)
        {
            Drift::Track converted(track.name);
            QuatFloat    previous(1.0f, 0.0f, 0.0f, 0.0f);
            bool         hasPrevious = false;

            for (const Box::AnimationKeyframe& keyframe : track.keyframes)
            {
                std::vector<float> packed = packTransform(keyframe.transform);
                if (hasPrevious)
                {
                    alignPackedRotation(packed, previous);
                }

                if (packed.size() >= 7)
                {
                    previous    = QuatFloat(packed.at(3), packed.at(4), packed.at(5), packed.at(6));
                    hasPrevious = true;
                }

                converted.addKeyframe(keyframe.time,
                                      packed,
                                      keyframe.easing.isEmpty() ? Drift::EasingCurve::sLinear()
                                                                : Drift::EasingCurve::sFromString(keyframe.easing));
            }

            clip.addTrack(converted);
        }

        return clip;
    }

    static String animationId(const Box::Animation* inAnimation)
    {
        if (!inAnimation)
        {
            return "";
        }

        if (!inAnimation->getClip().name.isEmpty())
        {
            return inAnimation->getClip().name;
        }

        return inAnimation->getId();
    }

    static const Actor* rootActor(const Object* inObject)
    {
        const Actor* actor = nullptr;
        for (const Object* node = inObject; node != nullptr; node = node->getParent())
        {
            if (const Actor* next = dynamic_cast<const Actor*>(node))
            {
                actor = next;
            }
        }

        return actor;
    }

    CMesh::CMesh()
        : Component(),
          mesh(),
          rendering(MeshRendering::None),
          m_flags(Renderer::DrawPoly3DFlag::Lit | Renderer::DrawPoly3DFlag::Shadow),
          m_emissiveStrength(1.0f),
          m_asset(nullptr),
          m_skeleton(nullptr),
          m_animations({}),
          m_animationById({}),
          m_queue(),
          m_bones({}),
          m_skins({}),
          m_drawGroups({})
    {}

    void CMesh::onLoad()
    {
        if (!m_asset && !mesh.isEmpty())
        {
            setMesh(mesh);
        }
    }

    void CMesh::onPropertyEdited(const String& inName)
    {
        if (inName.equals("mesh"))
        {
            setMesh(mesh);
        }
    }

    void CMesh::onAttachment(Object* inParent)
    {
        if (!inParent)
        {
            return;
        }

        inParent->addBounds(getBounds());
    }

    bool CMesh::isDrawable() const
    {
        return hasMesh() && isActive();
    }

    bool CMesh::isVisibleTo(const Object* inView) const
    {
        const Actor* owner      = rootActor(this);
        const bool   bOwnerView = owner != nullptr && owner == rootActor(inView);
        if (has(rendering, MeshRendering::OwnerVisible) && !bOwnerView)
        {
            return false;
        }

        if (has(rendering, MeshRendering::OwnerInvisible) && bOwnerView)
        {
            return false;
        }

        return true;
    }

    bool CMesh::hasMesh() const
    {
        return m_asset != nullptr;
    }

    void CMesh::setMesh(const FileSystem::Path& inFilePath)
    {
        mesh = inFilePath;

        if (inFilePath.isEmpty())
        {
            return;
        }

        Box::Engine* box = getBox();
        if (!box)
        {
            return;
        }

        clearAnimations();
        m_skeleton = nullptr;
        m_asset    = box->load<Box::Mesh>(inFilePath);

        bindSkeleton();
        if (m_asset)
        {
            for (const Box::AssetReference& animation : m_asset->getAnimations())
            {
                addAnimation(animation.getSource());
            }
        }

        generateBounds();
        evaluatePose();
        rebuildDrawGroups();
    }

    const Box::Mesh* CMesh::getMesh() const
    {
        return m_asset;
    }

    bool CMesh::hasSkeleton() const
    {
        return m_skeleton != nullptr;
    }

    const Box::Skeleton* CMesh::getSkeleton() const
    {
        return m_skeleton;
    }

    void CMesh::appendDebugWireframe(Vertex::List&                          outLines,
                                     Renderer::DrawPoly3DCommandMesh::List& outMeshes,
                                     const Renderer::Draw::Reference&       inSphereReference,
                                     const Vec4&                            inColor) const
    {
        if (!m_skeleton || m_bones.empty())
        {
            return;
        }

        const Box::SkeletonBoneEntry::List& entries = m_skeleton->getEntries();
        if (entries.size() != m_bones.size())
        {
            return;
        }

        const Mat4        meshWorld = getMatrix();
        std::vector<Vec3> positions(m_bones.size());
        Vec3              min = Vec3(0.0f);
        Vec3              max = Vec3(0.0f);

        for (std::size_t i = 0; i < m_bones.size(); i++)
        {
            positions[i] = (meshWorld * m_bones[i]).getTranslation();

            if (i == 0)
            {
                min = positions[i];
                max = positions[i];

                continue;
            }

            min.x = std::min(min.x, positions[i].x);
            min.y = std::min(min.y, positions[i].y);
            min.z = std::min(min.z, positions[i].z);
            max.x = std::max(max.x, positions[i].x);
            max.y = std::max(max.y, positions[i].y);
            max.z = std::max(max.z, positions[i].z);
        }

        const Vec3  extent    = max - min;
        const float jointSize = std::max(0.06f, std::max(std::max(extent.x, extent.y), extent.z) * 0.028f);

        outLines.reserve(outLines.size() + entries.size() * 2);
        outMeshes.reserve(outMeshes.size() + entries.size());

        for (std::size_t i = 0; i < entries.size(); i++)
        {
            const std::int32_t parentIndex = entries[i].parentIndex;
            if (parentIndex < 0 || static_cast<std::size_t>(parentIndex) >= positions.size())
            {
                continue;
            }

            Renderer::Debug::appendSegment(outLines,
                                           positions[static_cast<std::size_t>(parentIndex)],
                                           positions[i],
                                           inColor);
        }

        if (inSphereReference.isEmpty())
        {
            return;
        }

        const float jointRadius = jointSize * 0.42f;
        for (std::size_t i = 0; i < entries.size(); i++)
        {
            Transform transform;
            transform.setTranslation(positions[i]);
            transform.setScale(jointRadius);

            Renderer::DrawPoly3DCommandMesh joint;
            joint.model                                                        = inSphereReference;
            joint.textures[static_cast<std::uint8_t>(TextureMaterial::Albedo)] = Box::Texture::GRAY_REFERENCE;
            joint.instance.model                                               = transform.getMatrix();
            joint.instance.flags                                               = Renderer::DrawPoly3DFlag::Foreground;
            outMeshes.push_back(joint);
        }
    }

    const std::vector<const Box::Animation*>& CMesh::getAnimations() const
    {
        return m_animations;
    }

    bool CMesh::hasAnimation(const String& inId) const
    {
        return !resolveAnimationId(inId).isEmpty();
    }

    const Box::Animation* CMesh::getAnimation(const String& inId) const
    {
        const auto found = m_animationById.find(resolveAnimationId(inId));
        if (found == m_animationById.end())
        {
            return nullptr;
        }

        return found->second;
    }

    void CMesh::addAnimation(const FileSystem::Path& inFilePath)
    {
        if (inFilePath.isEmpty())
        {
            return;
        }

        Box::Engine* box = getBox();
        if (!box)
        {
            return;
        }

        const Box::Animation* animation = box->load<Box::Animation>(inFilePath);
        if (!animation)
        {
            return;
        }

        if (!m_skeleton)
        {
            const bool bHasSkeleton = static_cast<bool>(animation->hasSkeleton());

            if (bHasSkeleton)
            {
                m_skeleton = box->load<Box::Skeleton>(animation->getSkeleton().getSource());
            }

            const bool bAssetHasSkeleton = !bHasSkeleton && (m_asset && m_asset->hasSkeleton());

            if (bAssetHasSkeleton)
            {
                m_skeleton = box->load<Box::Skeleton>(m_asset->getSkeleton().getSource());
            }
        }

        const String id = animationId(animation);
        if (id.isEmpty())
        {
            return;
        }

        const auto found     = m_animationById.find(id);
        const bool bFoundEnd = static_cast<bool>(found == m_animationById.end());

        if (bFoundEnd)
        {
            m_animations.push_back(animation);
        }

        if (!bFoundEnd)
        {
            for (const Box::Animation*& slot : m_animations)
            {
                if (slot == found->second)
                {
                    slot = animation;

                    break;
                }
            }
        }

        m_animationById[id] = animation;

        Drift::Clip clip = toDriftClip(animation->getClip());
        clip.name        = id;
        m_queue.add(clip);
    }

    void CMesh::removeAnimation(const String& inId)
    {
        const String id    = resolveAnimationId(inId);
        const auto   found = m_animationById.find(id);
        if (found == m_animationById.end())
        {
            return;
        }

        const Box::Animation* animation = found->second;
        m_animations.erase(std::remove(m_animations.begin(), m_animations.end(), animation), m_animations.end());
        m_animationById.erase(found);
        m_queue.remove(id);

        if (m_queue.isIdle())
        {
            setCanTick(false);
            evaluatePose();
        }
    }

    void CMesh::clearAnimations()
    {
        stopAnimation();
        m_animations.clear();
        m_animationById.clear();
        m_queue.clear();
    }

    void CMesh::playAnimation(const String& inId)
    {
        const String id = resolveAnimationId(inId);
        if (id.isEmpty())
        {
            return;
        }

        m_queue.play(id);
        setCanTick(true);
        evaluatePose();
    }

    void CMesh::queueAnimation(const String& inId)
    {
        const String id = resolveAnimationId(inId);
        if (id.isEmpty())
        {
            return;
        }

        m_queue.enqueue(id);
        setCanTick(true);
        evaluatePose();
    }

    void CMesh::stopAnimation()
    {
        m_queue.stop();
        setCanTick(false);
        evaluatePose();
    }

    bool CMesh::isPlayingAnimation() const
    {
        return m_queue.isPlaying();
    }

    const String& CMesh::getPlayingAnimation() const
    {
        return m_queue.getPlaying();
    }

    Mat4 CMesh::getGroupMatrix(const Box::MeshGroup& inGroup) const
    {
        const Mat4& local = inGroup.getModelMatrix();
        if (m_skins.empty() || !m_skeleton)
        {
            return local;
        }

        const std::int32_t index = findBoundBone(inGroup);
        if (index < 0 || static_cast<std::size_t>(index) >= m_skins.size())
        {
            return local;
        }

        return m_skins.at(static_cast<std::size_t>(index)) * local;
    }

    Mat4 CMesh::getGroupMatrix(const MeshDrawGroup& inGroup) const
    {
        if (m_skins.empty() || !m_skeleton || inGroup.boneIndex < 0 ||
            static_cast<std::size_t>(inGroup.boneIndex) >= m_skins.size())
        {
            return inGroup.local;
        }

        return m_skins.at(static_cast<std::size_t>(inGroup.boneIndex)) * inGroup.local;
    }

    void CMesh::appendDrawMeshes(Renderer::DrawPoly3DCommandMesh::List& outMeshes) const
    {
        if (m_drawGroups.empty())
        {
            return;
        }

        const Mat4&              matrix   = getMatrix();
        Renderer::DrawPoly3DFlag flags    = getFlags();
        const float              emissive = getEmissiveStrength();

        if (has(rendering, MeshRendering::Depthless))
        {
            flags |= Renderer::DrawPoly3DFlag::IgnoreDepth;
        }

        outMeshes.reserve(outMeshes.size() + m_drawGroups.size());
        for (const MeshDrawGroup& group : m_drawGroups)
        {
            Renderer::DrawPoly3DCommandMesh subcommand;
            subcommand.model                     = group.model;
            subcommand.textures                  = group.textures;
            subcommand.instance.model            = matrix * getGroupMatrix(group);
            subcommand.instance.flags            = flags;
            subcommand.instance.emissiveStrength = group.emissiveStrength * emissive;
            subcommand.instance.tileSize         = group.tileSize;

            outMeshes.emplace_back(std::move(subcommand));
        }
    }

    void CMesh::rebuildDrawGroups()
    {
        m_drawGroups.clear();
        if (!m_asset)
        {
            return;
        }

        for (const Box::MeshGroup& group : m_asset->getGroups())
        {
            MeshDrawGroup cached;
            cached.local            = group.getModelMatrix();
            cached.boneIndex        = findBoundBone(group);
            cached.emissiveStrength = group.getEmissiveStrength();
            cached.tileSize         = group.getTileSize();

            Box::Engine*      box   = getBox();
            const Box::Model* model = box ? box->load<Box::Model>(group.getModel().getSource()) : nullptr;
            if (!model && box)
            {
                model = box->load<Box::Model>(Box::Model::DEFAULT_SOURCE);
            }

            if (model)
            {
                cached.model = model->getUniqueId(group.getModel().getReference());
            }

            if (cached.model.isEmpty())
            {
                cached.model = group.getModel().getReference();
            }

            const Box::Material*    material = nullptr;
            const FileSystem::Path& source   = group.getMaterial().getSource();
            if (!source.isEmpty())
            {
                if (box)
                {
                    if (const Box::Asset* loaded = box->findLoaded(source))
                    {
                        material = dynamic_cast<const Box::Material*>(loaded);
                    }

                    if (!material && group.hasMaterial())
                    {
                        material = box->load<Box::Material>(source);
                    }
                }
            }

            for (std::uint8_t slot = 0; slot < TEXTURE_MATERIAL_COUNT; slot++)
            {
                const TextureMaterial type        = static_cast<TextureMaterial>(slot);
                const bool            bHasTexture = static_cast<bool>(material && material->hasTexture(type));

                if (bHasTexture)
                {
                    cached.textures[slot] = material->getTexture(type).getReference();
                }

                const bool bDefaultAlbedo = !bHasTexture && (type == TextureMaterial::Albedo);
                if (bDefaultAlbedo)
                {
                    cached.textures[slot] = Box::Texture::DEFAULT_REFERENCE;
                }
            }

            m_drawGroups.push_back(std::move(cached));
        }
    }

    void CMesh::onTick(float inDeltaTime)
    {
        m_queue.tick(inDeltaTime);
    }

    void CMesh::bindSkeleton()
    {
        m_skeleton = nullptr;
        if (!m_asset || !m_asset->hasSkeleton())
        {
            return;
        }

        if (Box::Engine* box = getBox())
        {
            m_skeleton = box->load<Box::Skeleton>(m_asset->getSkeleton().getSource());
        }
    }

    String CMesh::resolveAnimationId(const String& inId) const
    {
        if (inId.isEmpty())
        {
            return "";
        }

        if (m_queue.has(inId) || m_animationById.find(inId) != m_animationById.end())
        {
            return inId;
        }

        for (const auto& [id, animation] : m_animationById)
        {
            if (animation && animation->getClip().getTrack(inId))
            {
                return id;
            }
        }

        return "";
    }

    std::int32_t CMesh::findBoundBone(const Box::MeshGroup& inGroup) const
    {
        if (!m_skeleton)
        {
            return -1;
        }

        const auto findIndex = [this](const String& inId) -> std::int32_t
        {
            if (inId.isEmpty())
            {
                return -1;
            }

            return m_skeleton->findIndex(inId);
        };

        const std::int32_t bound = findIndex(inGroup.getBone());
        if (bound >= 0)
        {
            return bound;
        }

        const std::int32_t named = findIndex(inGroup.getId());
        if (named >= 0)
        {
            return named;
        }

        const String& groupId = inGroup.getId();
        if (groupId.isEmpty())
        {
            return -1;
        }

        const Box::SkeletonBoneEntry::List& entries = m_skeleton->getEntries();
        std::int32_t                        best    = -1;
        std::size_t                         bestLen = 0;

        for (std::size_t i = 0; i < entries.size(); i++)
        {
            const String& boneId = entries.at(i).id;
            if (boneId.isEmpty() || boneId.size() < bestLen || !groupId.startsWith(boneId))
            {
                continue;
            }

            if (groupId.size() != boneId.size() && groupId.at(boneId.size()) != '_')
            {
                continue;
            }

            bestLen = boneId.size();
            best    = static_cast<std::int32_t>(i);
        }

        return best;
    }

    void CMesh::evaluatePose()
    {
        m_skins.clear();
        m_bones.clear();
        if (!m_skeleton)
        {
            return;
        }

        const Box::SkeletonBoneEntry::List& entries = m_skeleton->getEntries();
        m_skins.resize(entries.size(), Mat4::One);
        m_bones.resize(entries.size(), Mat4::One);

        for (std::size_t i = 0; i < entries.size(); i++)
        {
            Transform local = entries.at(i).transform;
            if (m_queue.isPlaying())
            {
                local = unpackTransform(m_queue.sample(entries.at(i).id), local);
            }

            const bool bParentIndexNonNegative = static_cast<bool>(entries.at(i).parentIndex >= 0);

            if (bParentIndexNonNegative)
            {
                m_bones[i] = m_bones.at(static_cast<std::size_t>(entries.at(i).parentIndex)) * local.getMatrix();
            }

            if (!bParentIndexNonNegative)
            {
                m_bones[i] = local.getMatrix();
            }

            m_skins[i] = m_bones[i] * entries.at(i).inverseBind;
        }
    }

    Renderer::DrawPoly3DFlag CMesh::getFlags() const
    {
        return m_flags;
    }

    void CMesh::setFlags(Renderer::DrawPoly3DFlag inValue)
    {
        m_flags = inValue;
    }

    bool CMesh::canCastShadows() const
    {
        return Renderer::has(m_flags, Renderer::DrawPoly3DFlag::Shadow);
    }

    void CMesh::setCanCastShadows(bool bInCanCastShadows)
    {
        setFlag(Renderer::DrawPoly3DFlag::Shadow, bInCanCastShadows);
    }

    bool CMesh::isLit() const
    {
        return Renderer::has(m_flags, Renderer::DrawPoly3DFlag::Lit);
    }

    void CMesh::setIsLit(bool bInIsLit)
    {
        setFlag(Renderer::DrawPoly3DFlag::Lit, bInIsLit);
    }

    bool CMesh::isForeground() const
    {
        return Renderer::has(m_flags, Renderer::DrawPoly3DFlag::Foreground);
    }

    void CMesh::setIsForeground(bool bInIsForeground)
    {
        setFlag(Renderer::DrawPoly3DFlag::Foreground, bInIsForeground);
    }

    bool CMesh::isOutlined() const
    {
        return Renderer::has(m_flags, Renderer::DrawPoly3DFlag::Outlined);
    }

    void CMesh::setIsOutlined(bool bInIsOutlined)
    {
        setFlag(Renderer::DrawPoly3DFlag::Outlined, bInIsOutlined);
    }

    float CMesh::getEmissiveStrength() const
    {
        return m_emissiveStrength;
    }

    void CMesh::setEmissiveStrength(float inValue)
    {
        m_emissiveStrength = std::max(0.0f, inValue);
    }

    void CMesh::setFlag(Renderer::DrawPoly3DFlag inFlag, bool bInIsEnabled)
    {
        if (bInIsEnabled)
        {
            m_flags |= inFlag;

            return;
        }

        m_flags &= ~inFlag;
    }

    void CMesh::generateBounds()
    {
        if (!hasMesh())
        {
            return;
        }

        static std::unordered_map<const Box::Mesh*, Bounds3D> boundsByMesh;

        auto cached = boundsByMesh.find(m_asset);
        if (cached == boundsByMesh.end())
        {
            Bounds3D bounds;

            for (const Box::MeshGroup& group : m_asset->getGroups())
            {
                Box::Engine*      box   = getBox();
                const Box::Model* model = box ? box->load<Box::Model>(group.getModel().getSource()) : nullptr;

                if (!model && box)
                {
                    model = box->load<Box::Model>(Box::Model::DEFAULT_SOURCE);
                }

                if (!model)
                {
                    continue;
                }

                const Vertex::List& vertices = model->getModel(group.getModel().getReference()).vertices;
                const Mat4&         local    = group.getModelMatrix();

                Vertex::List transformed;
                transformed.reserve(vertices.size());
                for (const Vertex& vertex : vertices)
                {
                    Vertex copy   = vertex;
                    copy.position = local * vertex.position;
                    transformed.push_back(copy);
                }

                bounds.add(transformed);
            }

            cached = boundsByMesh.emplace(m_asset, std::move(bounds)).first;
        }

        addBounds(cached->second);

        if (!isAttached())
        {
            return;
        }

        m_parent->addBounds(getBounds());
    }
}
