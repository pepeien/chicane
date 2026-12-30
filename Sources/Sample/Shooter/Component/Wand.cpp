#include "Sample/Shooter/Component/Wand.reflected.hpp"

#include <cmath>

#include <Chicane/Runtime/Scene/Component/Camera.hpp>
#include <Chicane/Smoke/Engine.hpp>

constexpr inline const char* FIRE_EFFECT   = "Assets/Sample/Shooter/Effects/Wand/Fire.bvfx";
constexpr inline float       TIP_CLEARANCE = 0.03f;

Wand::Wand()
    : Chicane::CMesh()
{
    rendering |= Chicane::MeshRendering::Depthless;
}

void Wand::onAttachment(Chicane::Object* inParent)
{
    Chicane::CMesh::onAttachment(inParent);

    Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(inParent);

    if (!camera || camera->getNearClip() <= 0.02f)
    {
        return;
    }

    camera->setNearClip(0.02f);
}

void Wand::playFire(const Chicane::Vec3& inAim, const Chicane::Vec3& inImpact) const
{
    const Chicane::Vec3 origin = muzzle(inAim);

    Chicane::Smoke::PlayInfo play;
    play.origin      = origin;
    play.destination = inImpact;
    play.bHasBeam    = true;

    play.transform.setTranslation(origin);

    if (Chicane::Smoke::Engine* smoke = getSmoke())
    {
        smoke->play(FIRE_EFFECT, play);
    }
}

Chicane::Vec3 Wand::muzzle(const Chicane::Vec3& inAim) const
{
    const float halfLength = std::fabs(getScale().y) * 0.5f;

    return getTranslation() + getForward() * halfLength + inAim * TIP_CLEARANCE;
}
