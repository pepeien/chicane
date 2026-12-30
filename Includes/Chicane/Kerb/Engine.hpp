#pragma once

#include <memory>
#include <vector>

#include "Chicane/Core/Math/Transform.hpp"
#include "Chicane/Core/Math/Vec/Vec3.hpp"

#include "Chicane/Kerb.hpp"
#include "Chicane/Kerb/Body.hpp"
#include "Chicane/Kerb/Body/CreateInfo.hpp"
#include "Chicane/Kerb/Body/Contact.hpp"
#include "Chicane/Kerb/Collision/Preset.hpp"
#include "Chicane/Kerb/Collision/Preset/Info.hpp"
#include "Chicane/Kerb/Gravity/Planet.hpp"
#include "Chicane/Kerb/Motion/Type.hpp"
#include "Chicane/Kerb/Object/Layer.hpp"

namespace Chicane
{
    namespace Kerb
    {
        class CHICANE_KERB Engine
        {
        public:
            struct Implementation;

        public:
            // Gravity
            static const Vec3& sGetZeroGravity();
            static const Vec3& sGetMercuryGravity();
            static const Vec3& sGetVenusGravity();
            static const Vec3& sGetEarthGravity();
            static const Vec3& sGetMoonGravity();
            static const Vec3& sGetMarsGravity();
            static const Vec3& sGetJupiterGravity();
            static const Vec3& sGetSaturnGravity();
            static const Vec3& sGetUranusGravity();
            static const Vec3& sGetNeptuneGravity();
            static const Vec3& sGetPlutoGravity();
            static const Vec3& sGetPlanetGravity(Planet inPlanet);

        public:
            Engine();
            ~Engine();
            Engine(const Engine&) = delete;
            Engine(Engine&&)      = delete;

        public:
            Engine& operator=(const Engine&) = delete;
            Engine& operator=(Engine&&)      = delete;

        public:
            bool hasCustomPreset(CollisionPreset inPreset) const;
            bool canCollide(ObjectLayer inA, ObjectLayer inB) const;
            void tick(float inDeltaTime); // seconds
            const Vec3& getGravity() const;
            void setZeroGravity();
            void setGravity(Planet inPlanet);
            void setGravity(const Vec3& inValue);
            void defineCollisionPreset(
                CollisionPreset inPreset, bool bInIsSensor, const std::vector<ObjectLayer>& inLayers
            );
            CollisionPresetInfo resolveCollisionPreset(CollisionPreset inPreset, MotionType inMotion) const;
            Body createBody(const BodyCreateInfo& inCreateInfo);
            void setBodyOwner(Body inBody, void* inOwner);
            void* getBodyOwner(Body inBody) const;
            std::vector<BodyContact> drainBodyContacts();
            void activateBody(Body inBody);
            void deactivateBody(Body inBody);
            void destroyBody(Body inBody);
            void setBodyMotion(Body inBody, MotionType inType);
            void setBodyObjectLayer(Body inBody, ObjectLayer inLayer);
            void setBodyMass(Body inBody, float inMass, float inMassScale = 1.0f);
            void setBodyGravityFactor(Body inBody, float inFactor);
            float getBodyGravityFactor(Body inBody) const;
            void addBodyImpulse(Body inBody, const Vec3& inDirection, float inForce, const Vec3& inLocation);
            Vec3 getBodyLinearVelocity(Body inBody) const;
            void setBodyLinearVelocity(Body inBody, const Vec3& inVelocity);
            void setBodyHorizontalVelocity(Body inBody, const Vec3& inVelocity);
            Transform getBodyTransform(Body inBody, bool bInShouldInterpolate = false) const;
            void setBodyTransform(Body inBody, const Transform& inValue);
            BodyPolygon getBodyPolygon(Body inBody) const;

        private:
            static void sInit();
            static void sShutdown();
            void applyObjectLayerPair(ObjectLayer inA, ObjectLayer inB, bool bInShouldCollide);

        private:
            std::unique_ptr<Implementation> m_implementation;
        };
    }
}
