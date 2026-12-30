#include "Chicane/Kerb/Object/Layer.reflected.hpp"

namespace Chicane
{
    namespace Kerb
    {
        static constexpr std::uint8_t LAYER_COUNT = static_cast<std::uint8_t>(ObjectLayer::Count);

        static bool                                                g_customPairs[LAYER_COUNT][LAYER_COUNT] = {};
        static std::function<void(ObjectLayer, ObjectLayer, bool)> g_pairCallback                          = {};

        ObjectLayer resolveObjectLayer(ObjectLayer inLayer, MotionType inMotion)
        {
            if (inLayer != ObjectLayer::Auto)
            {
                return inLayer;
            }

            return inMotion == MotionType::Static ? ObjectLayer::NonMoving : ObjectLayer::Moving;
        }

        bool canCollide(ObjectLayer inA, ObjectLayer inB)
        {
            const auto rank = [](ObjectLayer inLayer) { return static_cast<std::uint8_t>(inLayer); };

            if (rank(inA) >= rank(ObjectLayer::Count) || rank(inB) >= rank(ObjectLayer::Count) ||
                inA == ObjectLayer::NoCollision || inB == ObjectLayer::NoCollision)
            {
                return false;
            }

            if (isCustomLayer(inA) || isCustomLayer(inB))
            {
                return g_customPairs[rank(inA)][rank(inB)];
            }

            if (rank(inA) > rank(inB))
            {
                const ObjectLayer swap = inA;
                inA                    = inB;
                inB                    = swap;
            }

            switch (inA)
            {
            case ObjectLayer::NonMoving:
                return inB != ObjectLayer::NonMoving;

            case ObjectLayer::Moving:
                return true;

            case ObjectLayer::Pawn:
                return inB != ObjectLayer::Debris;

            case ObjectLayer::PhysicsBody:
                return true;

            case ObjectLayer::Projectile:
                return inB == ObjectLayer::Trigger || inB == ObjectLayer::Debris;

            case ObjectLayer::Trigger:
                return inB == ObjectLayer::Debris;

            default:
                return false;
            }
        }

        void clearCustomLayerPairs(ObjectLayer inLayer)
        {
            if (!isCustomLayer(inLayer))
            {
                return;
            }

            for (std::uint8_t other = 0; other < LAYER_COUNT; ++other)
            {
                setCustomLayerPair(inLayer, static_cast<ObjectLayer>(other), false);
            }
        }

        void setCustomLayerPair(ObjectLayer inLayer, ObjectLayer inOther, bool bInShouldCollide)
        {
            const auto rank = [](ObjectLayer inValue) { return static_cast<std::uint8_t>(inValue); };

            if (!isCustomLayer(inLayer) || rank(inOther) >= LAYER_COUNT || inOther == ObjectLayer::NoCollision)
            {
                return;
            }

            const std::uint8_t a = rank(inLayer);
            const std::uint8_t b = rank(inOther);

            if (g_customPairs[a][b] == bInShouldCollide)
            {
                return;
            }

            g_customPairs[a][b] = bInShouldCollide;
            g_customPairs[b][a] = bInShouldCollide;

            if (g_pairCallback)
            {
                g_pairCallback(inLayer, inOther, bInShouldCollide);
            }
        }

        void setObjectLayerPairCallback(std::function<void(ObjectLayer, ObjectLayer, bool)> inCallback)
        {
            g_pairCallback = std::move(inCallback);
        }
    }
}
