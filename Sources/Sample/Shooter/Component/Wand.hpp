#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Runtime/Scene/Component/Mesh.hpp>

CH_TYPE(Type = (Manual), Alias = (Wand))
class Wand : public Chicane::CMesh
{
public:
    CH_CONSTRUCTOR()
    Wand();

protected:
    void onAttachment(Chicane::Object* inParent) override;

public:
    void playFire(const Chicane::Vec3& inAim, const Chicane::Vec3& inImpact) const;

private:
    Chicane::Vec3 muzzle(const Chicane::Vec3& inAim) const;

public:
    static constexpr inline const char* ID = "Wand";
};
