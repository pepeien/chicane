#include "Chicane/Kerb.hpp"

#include <atomic>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/RegisterTypes.h>

namespace Chicane
{
    namespace Kerb
    {
        static std::atomic<int> g_users {0};

        void init()
        {
            if (g_users.fetch_add(1) != 0)
            {
                return;
            }

            JPH::RegisterDefaultAllocator();

            JPH::Factory::sInstance = new JPH::Factory();

            JPH::RegisterTypes();
        }

        void shutdown()
        {
            if (g_users.fetch_sub(1) != 1)
            {
                return;
            }

            JPH::UnregisterTypes();

            delete JPH::Factory::sInstance;
            JPH::Factory::sInstance = nullptr;
        }
    }
}