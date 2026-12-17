#pragma once

#include <mutex>
#include <vector>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Collision/ContactListener.h>

#include "Record.hpp"

namespace Chicane
{
    namespace Kerb
    {
        class ContactRelay final : public JPH::ContactListener
        {

        public:
            void OnContactAdded(
                const JPH::Body& inBody1, const JPH::Body& inBody2, const JPH::ContactManifold&, JPH::ContactSettings&
            ) override
            {
                push(inBody1, inBody2);
            }

            void OnContactPersisted(
                const JPH::Body& inBody1, const JPH::Body& inBody2, const JPH::ContactManifold&, JPH::ContactSettings&
            ) override
            {
                push(inBody1, inBody2);
            }

            void push(const JPH::Body& inBody1, const JPH::Body& inBody2)
            {
                const std::lock_guard<std::mutex> lock(mutex);
                pairs.push_back(
                    {inBody1.GetID().GetIndexAndSequenceNumber(), inBody2.GetID().GetIndexAndSequenceNumber()}
                );
            }

        public:
            std::mutex                 mutex;
            std::vector<ContactRecord> pairs;
        };
    }
}
