#include "Chicane/Runtime/Scene/Component/Physics.reflected.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>

#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Kerb/Engine.hpp"
#include "Chicane/Kerb/Collision/Preset/Info.hpp"
#include "Chicane/Renderer/Debug.hpp"
#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"

namespace Chicane
{
    static Vec3 localBoundsSize(const Bounds3D& inBounds)
    {
        const Vec3& min = inBounds.getMin().base;
        const Vec3& max = inBounds.getMax().base;

        if (min.x >= max.x || min.y >= max.y || min.z >= max.z)
        {
            return Vec3::sZero();
        }

        return Vec3(max.x - min.x, max.y - min.y, max.z - min.z);
    }

    static bool changed(const Vec3& inLeft, const Vec3& inRight)
    {
        return std::abs(inLeft.x - inRight.x) > 0.01f || std::abs(inLeft.y - inRight.y) > 0.01f ||
               std::abs(inLeft.z - inRight.z) > 0.01f;
    }

    static Bounds3D scaledWorldBounds(const Bounds3D& inBounds, const Vec3& inCenter, const Vec3& inScale)
    {
        const Vec3 half = inBounds.getSize() * inScale * 0.5f;

        Vertex::List corners(2);

        corners.at(0).position = inCenter - half;
        corners.at(1).position = inCenter + half;

        Bounds3D bounds(corners);

        bounds.transform(Mat4(1.0f));

        return bounds;
    }

    CPhysics::CPhysics()
        : Component(),
          body({}),
          m_body(Kerb::Body::sInvalid()),
          m_flags(PhysicsFlags::None)
    {}

    CPhysics::~CPhysics()
    {
        destroyBody();
    }

    void CPhysics::onLoad()
    {
        ensureBody();
    }

    void CPhysics::onUnload()
    {
        destroyBody();
    }

    void CPhysics::onTick(float)
    {
        if (!canCollide())
        {
            return;
        }

        if (body.motion == Kerb::MotionType::Kinematic)
        {
            applyBodyTransform();

            return;
        }

        if (body.motion != Kerb::MotionType::Dynamic)
        {
            return;
        }

        const Transform transform = getKerb()->getBodyTransform(m_body, true);
        const Vec3      location  = transform.getTranslation() - m_sync.actorToBody;

        if (!m_parent || !changed(location, m_parent->getTranslation()))
        {
            return;
        }

        m_flags |= PhysicsFlags::PullingActor;

        m_parent->setAbsoluteTranslation(location);

        m_flags &= ~PhysicsFlags::PullingActor;
    }

    void CPhysics::onActivation()
    {
        ensureBody();

        if (hasBody())
        {
            syncBody();
        }

        if (!hasBody())
        {
            return;
        }

        getKerb()->activateBody(m_body);
    }

    void CPhysics::onDeactivation()
    {
        if (!hasBody())
        {
            return;
        }

        getKerb()->deactivateBody(m_body);
    }

    void CPhysics::onRefresh()
    {
        Object::onRefresh();
        syncBody();
    }

    void CPhysics::onPropertyEdited(const String& inName)
    {
        const std::vector<String> parts = inName.split('.');
        const String              name  = parts.empty() ? inName : parts.back();

        if (name.equals("shape"))
        {
            setShape(body.shape);

            return;
        }

        if (name.equals("motion"))
        {
            setMotion(body.motion);

            return;
        }

        if (name.equals("mass"))
        {
            setMass(body.mass);

            return;
        }

        if (name.equals("massScale"))
        {
            setMassScale(body.massScale);

            return;
        }

        if (name.equals("gravityFactor"))
        {
            setGravityFactor(body.gravityFactor);

            return;
        }

        if (name.equals("layer"))
        {
            setObjectLayer(body.layer);

            return;
        }

        if (name.equals("preset"))
        {
            setCollisionPreset(body.preset);

            return;
        }

        if (name.equals("bShouldUsePreset"))
        {
            if (body.bShouldUsePreset)
            {
                setCollisionPreset(body.preset);

                return;
            }

            if (hasBody())
            {
                syncCollisionSettings();
            }

            return;
        }

        if (name.equals("bSensor"))
        {
            setSensor(body.bIsSensor);
        }
    }

    Kerb::BodyShape CPhysics::getShape() const
    {
        return body.shape;
    }

    void CPhysics::appendDebugWireframe(Vertex::List& outVertices, const Vec4& inColor) const
    {
        if (!hasBody())
        {
            return;
        }

        const Transform  transform = getKerb()->getBodyTransform(m_body);
        const QuatFloat& rotation  = transform.getRotation().get();
        const Vec3       center    = transform.getTranslation();
        const Vec3       size      = body.bounds.getSize();

        if (body.shape == Kerb::BodyShape::Capsule)
        {
            const float radius     = std::max(0.05f, std::min(size.x, size.y) * 0.5f);
            const float halfHeight = std::max(0.0f, size.z * 0.5f - radius);

            Renderer::Debug::appendCapsule(outVertices, center, rotation, radius, halfHeight, inColor);

            return;
        }

        if (body.shape == Kerb::BodyShape::Polygon)
        {
            const Kerb::BodyPolygon polygon = getKerb()->getBodyPolygon(m_body);

            if (polygon.first.size() < 3 || polygon.second.empty())
            {
                return;
            }

            for (std::size_t i = 0; i + 2 < polygon.first.size(); i += 3)
            {
                const Vertex::Index i0 = polygon.first[i];
                const Vertex::Index i1 = polygon.first[i + 1];
                const Vertex::Index i2 = polygon.first[i + 2];

                if (i0 >= polygon.second.size() || i1 >= polygon.second.size() || i2 >= polygon.second.size())
                {
                    continue;
                }

                const Vec3& p0 = polygon.second[i0].position;
                const Vec3& p1 = polygon.second[i1].position;
                const Vec3& p2 = polygon.second[i2].position;

                Renderer::Debug::appendSegment(outVertices, p0, p1, inColor);
                Renderer::Debug::appendSegment(outVertices, p1, p2, inColor);
                Renderer::Debug::appendSegment(outVertices, p2, p0, inColor);
            }

            return;
        }

        Renderer::Debug::appendBox(
            outVertices,
            center,
            rotation,
            Vec3(size.x * 0.5f, size.y * 0.5f, size.z * 0.5f),
            inColor
        );
    }

    void CPhysics::setShape(Kerb::BodyShape inType)
    {
        body.shape = inType;

        if (hasBody())
        {
            rebuildBody();
        }
    }

    void CPhysics::setShape(const Kerb::BodyPolygon& inPolygon)
    {
        body.shape   = Kerb::BodyShape::Polygon;
        body.polygon = inPolygon;

        if (hasBody())
        {
            rebuildBody();
        }
    }

    void CPhysics::setMotion(Kerb::MotionType inType)
    {
        const bool bChanged = body.motion != inType;
        body.motion         = inType;

        if (hasBody() && bChanged)
        {
            rebuildBody();
        }

        syncTickState();
    }

    void CPhysics::setMass(float inMass)
    {
        body.mass = inMass;

        if (hasBody())
        {
            getKerb()->setBodyMass(m_body, body.mass, body.massScale);
        }
    }

    void CPhysics::setMassScale(float inScale)
    {
        body.massScale = inScale;

        if (hasBody())
        {
            getKerb()->setBodyMass(m_body, body.mass, body.massScale);
        }
    }

    void CPhysics::setGravityFactor(float inFactor)
    {
        body.gravityFactor = inFactor;

        if (hasBody())
        {
            getKerb()->setBodyGravityFactor(m_body, body.gravityFactor);
        }
    }

    float CPhysics::getGravityFactor() const
    {
        if (hasBody())
        {
            return getKerb()->getBodyGravityFactor(m_body);
        }

        return body.gravityFactor;
    }

    void CPhysics::setObjectLayer(Kerb::ObjectLayer inLayer)
    {
        body.layer            = inLayer;
        body.bShouldUsePreset = false;

        if (hasBody())
        {
            syncCollisionSettings();
        }
    }

    void CPhysics::setCollisionPreset(Kerb::CollisionPreset inPreset)
    {
        const bool bWasSensor = body.bIsSensor;
        body.preset           = inPreset;
        body.bShouldUsePreset = true;

        const Kerb::CollisionPresetInfo info = getKerb() ? getKerb()->resolveCollisionPreset(inPreset, body.motion)
                                                         : Kerb::resolveCollisionPreset(inPreset, body.motion);

        if (info.layer != Kerb::ObjectLayer::Auto)
        {
            body.layer     = info.layer;
            body.bIsSensor = info.bIsSensor;
        }

        if (!hasBody())
        {
            return;
        }

        if (bWasSensor != body.bIsSensor)
        {
            rebuildBody();

            return;
        }

        syncCollisionSettings();
    }

    void CPhysics::setCollisionGroup(const Kerb::CollisionGroup& inGroup)
    {
        body.group = inGroup;

        if (hasBody())
        {
            rebuildBody();
        }
    }

    void CPhysics::setSensor(bool bInIsSensor)
    {
        if (body.bIsSensor == bInIsSensor)
        {
            return;
        }

        body.bIsSensor = bInIsSensor;

        if (hasBody())
        {
            rebuildBody();
        }
    }

    void CPhysics::moveTo(const Vec3& inLocation)
    {
        if (!hasBody() || !isAttached())
        {
            return;
        }

        getKerb()->setBodyTransform(m_body, makeBodyTransform(inLocation));
    }

    void CPhysics::moveBy(const Vec3& inOffset)
    {
        if (!hasBody() || !isAttached())
        {
            return;
        }

        const Vec3 current = getKerb()->getBodyTransform(m_body).getTranslation();

        moveTo(current + inOffset);
    }

    Vec3 CPhysics::getLinearVelocity() const
    {
        if (!hasBody())
        {
            return Vec3::sZero();
        }

        return getKerb()->getBodyLinearVelocity(m_body);
    }

    void CPhysics::setLinearVelocity(const Vec3& inVelocity)
    {
        if (!hasBody() || !isAttached())
        {
            return;
        }

        getKerb()->setBodyLinearVelocity(m_body, inVelocity);
    }

    void CPhysics::setHorizontalVelocity(const Vec3& inVelocity)
    {
        if (!hasBody() || !isAttached())
        {
            return;
        }

        getKerb()->setBodyHorizontalVelocity(m_body, inVelocity);
    }

    void CPhysics::addImpulse(const Vec3& inDirection, float inForce, const Vec3& inLocation)
    {
        if (!canCollide())
        {
            return;
        }

        getKerb()->addBodyImpulse(m_body, inDirection, inForce, inLocation);
    }

    void CPhysics::dispatchContacts(Kerb::Engine& inKerb)
    {
        const std::vector<Kerb::BodyContact> contacts = inKerb.drainBodyContacts();

        if (contacts.empty())
        {
            return;
        }

        CH_TRACER_SCOPE_SLICE("Physics", "Component", "Contacts");

        std::unordered_set<std::uint64_t> seen;

        seen.reserve(contacts.size());

        for (const Kerb::BodyContact& contact : contacts)
        {
            const std::uint32_t low  = std::min(contact.first.value(), contact.second.value());
            const std::uint32_t high = std::max(contact.first.value(), contact.second.value());
            const std::uint64_t key  = (static_cast<std::uint64_t>(low) << 32) | high;

            if (!seen.insert(key).second)
            {
                continue;
            }

            CPhysics* first  = static_cast<CPhysics*>(inKerb.getBodyOwner(contact.first));
            CPhysics* second = static_cast<CPhysics*>(inKerb.getBodyOwner(contact.second));

            if (!first || !second || first == second || !first->canCollide() || !second->canCollide())
            {
                continue;
            }

            Actor* left  = dynamic_cast<Actor*>(first->getParent());
            Actor* right = dynamic_cast<Actor*>(second->getParent());

            if (!left || !right || left == right)
            {
                continue;
            }

            left->collideWith(right);
            right->collideWith(left);
        }
    }

    bool CPhysics::canCollide() const
    {
        return isAttached() && isActive() && hasBody();
    }

    bool CPhysics::hasBody() const
    {
        return m_body.isValid();
    }

    void CPhysics::ensureBody()
    {
        if (hasBody() || !isAttached() || !getKerb())
        {
            return;
        }

        captureSyncedTransform();

        const Vec3 center  = m_parent->getBounds().getCenter() + (getTranslation() - getAbsoluteTranslation());
        m_sync.actorToBody = center - m_parent->getTranslation();
        body.bounds        = scaledWorldBounds(m_parent->getBounds(), center, getRelativeScale());
        m_body             = getKerb()->createBody(body);

        if (!hasBody())
        {
            syncTickState();

            return;
        }

        getKerb()->setBodyOwner(m_body, this);

        if (isActive())
        {
            getKerb()->activateBody(m_body);
        }

        applyBodyTransform();
        syncTickState();
    }

    void CPhysics::destroyBody()
    {
        if (!hasBody())
        {
            return;
        }

        if (Kerb::Engine* kerb = getKerb())
        {
            kerb->destroyBody(m_body);
        }

        m_body = Kerb::Body::sInvalid();

        syncTickState();
    }

    void CPhysics::rebuildBody()
    {
        const bool bWasActive = isActive() && hasBody();

        destroyBody();
        ensureBody();

        if (bWasActive && hasBody())
        {
            getKerb()->activateBody(m_body);
        }
    }

    void CPhysics::syncBody()
    {
        if (has(m_flags, PhysicsFlags::SyncingBody) || !isAttached() || !hasBody() || !m_parent)
        {
            return;
        }

        const Vec3 scale     = getScale();
        const Vec3 localSize = localBoundsSize(m_parent->getBounds());

        if (changed(scale, m_sync.scale) || changed(localSize, m_sync.localSize))
        {
            m_flags |= PhysicsFlags::SyncingBody;

            rebuildBody();

            m_flags &= ~PhysicsFlags::SyncingBody;

            return;
        }

        const bool bRelativeMoved = changed(getRelativeTranslation(), m_sync.relativeTranslation) ||
                                    changed(getRelativeRotation().getAngles(), m_sync.relativeRotation);

        const bool bParentTranslated = m_parent && changed(m_parent->getTranslation(), m_sync.parentTranslation);
        const bool bParentRotated =
            m_parent && changed(m_parent->getAbsoluteRotation().getAngles(), m_sync.parentRotation);
        const bool bLockRotation = body.motion == Kerb::MotionType::Dynamic && body.shape == Kerb::BodyShape::Capsule;
        const bool bParentMoved  = bParentTranslated || (bParentRotated && !bLockRotation);
        const bool bAuthoredMove = bParentMoved && !has(m_flags, PhysicsFlags::PullingActor);
        const bool bPushBody     = body.motion != Kerb::MotionType::Dynamic || bRelativeMoved || bAuthoredMove;

        if (bPushBody)
        {
            applyBodyTransform();
        }

        if (bParentTranslated && !has(m_flags, PhysicsFlags::PullingActor) &&
            body.motion == Kerb::MotionType::Dynamic && getKerb())
        {
            getKerb()->setBodyLinearVelocity(m_body, Vec3::sZero());
        }

        if (bPushBody || bParentMoved)
        {
            captureSyncedTransform();
        }
    }

    void CPhysics::syncTickState()
    {
        setCanTick(hasBody() && body.motion != Kerb::MotionType::Static);
    }

    void CPhysics::syncCollisionSettings()
    {
        if (!hasBody())
        {
            return;
        }

        Kerb::ObjectLayer resolved = Kerb::resolveObjectLayer(body.layer, body.motion);

        if (body.bShouldUsePreset)
        {
            const Kerb::ObjectLayer presetLayer =
                getKerb() ? getKerb()->resolveCollisionPreset(body.preset, body.motion).layer
                          : Kerb::resolveCollisionPreset(body.preset, body.motion).layer;

            if (presetLayer != Kerb::ObjectLayer::Auto)
            {
                resolved = presetLayer;
            }
        }

        getKerb()->setBodyObjectLayer(m_body, resolved);
    }

    void CPhysics::captureSyncedTransform()
    {
        m_sync.scale               = getScale();
        m_sync.localSize           = m_parent ? localBoundsSize(m_parent->getBounds()) : Vec3::sZero();
        m_sync.relativeTranslation = getRelativeTranslation();
        m_sync.relativeRotation    = getRelativeRotation().getAngles();
        m_sync.parentTranslation   = m_parent ? m_parent->getTranslation() : Vec3::sZero();
        m_sync.parentRotation      = m_parent ? m_parent->getAbsoluteRotation().getAngles() : Vec3::sZero();
    }

    Vec3 CPhysics::colliderCenter() const
    {
        if (!m_parent)
        {
            return getTranslation();
        }

        return m_parent->getTranslation() + m_sync.actorToBody;
    }

    void CPhysics::applyBodyTransform()
    {
        if (!hasBody() || !m_parent)
        {
            return;
        }

        Transform transform = makeBodyTransform(colliderCenter());

        if (body.motion == Kerb::MotionType::Dynamic && body.shape == Kerb::BodyShape::Capsule)
        {
            transform.setRotation(getKerb()->getBodyTransform(m_body).getRotation());
        }

        getKerb()->setBodyTransform(m_body, transform);
    }

    Transform CPhysics::makeBodyTransform(const Vec3& inLocation) const
    {
        Transform transform;

        transform.setScale(getScale());
        transform.setRotation(getRotation());
        transform.setTranslation(inLocation);

        return transform;
    }
}
