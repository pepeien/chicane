#include "Chicane/Runtime/Scene/Actor.reflected.hpp"

#include "Chicane/Runtime/Scene.hpp"

namespace Chicane
{
    Actor::Actor()
        : Object(),
          m_flags(ActorFlags::None)
    {}

    bool Actor::canCollide() const
    {
        return has(m_flags, ActorFlags::CanCollide);
    }

    void Actor::setCanCollide(bool bInCanCollide)
    {
        ((bInCanCollide) ? (m_flags |= ActorFlags::CanCollide) : (m_flags &= ~ActorFlags::CanCollide));
    }

    bool Actor::isCollidingWith(const Actor* inSubject) const
    {
        if (!inSubject)
        {
            return false;
        }

        return isCollidingWith(inSubject->getBounds());
    }

    bool Actor::isCollidingWith(const Bounds3D& inBounds) const
    {
        return getBounds().intersects(inBounds);
    }

    bool Actor::isCollidingWith(const Vec3& inPoint) const
    {
        return getBounds().intersects(inPoint);
    }

    void Actor::collideWith(const Actor* inSubject)
    {
        if (!canCollide() || !inSubject)
        {
            return;
        }

        onCollision(inSubject);
    }
}