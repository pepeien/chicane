#pragma once

#include "Chicane/Core/Math/Bounds/3D.hpp"
#include "Chicane/Core/Reflection.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Actor/Flags.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"

namespace Chicane
{
    CH_TYPE(Manual, Group = "Actor | Actor")
    class CHICANE_RUNTIME Actor : public Object
    {
    public:
        static constexpr inline const char* TAG_ID = "Actor";

    public:
        CH_CONSTRUCTOR()
        Actor();

    protected:
        inline virtual void onCollision(const Actor* inSubject) { return; }

    public:
        bool canCollide() const;
        bool isCollidingWith(const Actor* inSubject) const;
        bool isCollidingWith(const Bounds3D& inBounds) const;
        bool isCollidingWith(const Vec3& inPoint) const;
        void setCanCollide(bool bInCanCollide);
        void collideWith(const Actor* inSubject);

    protected:
        // Flags
        ActorFlags m_flags;
    };
}