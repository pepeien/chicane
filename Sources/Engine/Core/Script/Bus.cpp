#include "Chicane/Core/Script/Bus.hpp"

#include <algorithm>

namespace Chicane
{
    namespace Script
    {
        static bool eraseToken(std::unordered_map<String, std::vector<Slot>>& inSlots, std::uint64_t inToken)
        {
            for (auto& [name, slots] : inSlots)
            {
                const auto found = std::remove_if(slots.begin(),
                                                  slots.end(),
                                                  [inToken](const Slot& slot) { return slot.token == inToken; });

                if (found == slots.end())
                {
                    continue;
                }

                slots.erase(found, slots.end());

                return true;
            }

            return false;
        }

        static void dispatch(const std::vector<Slot>& inSlots, const String& inData)
        {
            for (const Slot& slot : inSlots)
            {
                if (slot.callback)
                {
                    slot.callback(inData);
                }
            }
        }

        Bus::Bus()
            : m_next(1),
              m_slots({}),
              m_addressed({})
        {}

        std::uint64_t Bus::subscribe(const String& inName, Callback inCallback)
        {
            const std::uint64_t token = m_next++;
            m_slots[inName].push_back({token, std::move(inCallback)});

            return token;
        }

        std::uint64_t Bus::subscribe(const String& inId, const String& inName, Callback inCallback)
        {
            if (inId.isEmpty())
            {
                return subscribe(inName, std::move(inCallback));
            }

            const std::uint64_t token = m_next++;
            m_addressed[inId][inName].push_back({token, std::move(inCallback)});

            return token;
        }

        void Bus::unsubscribe(std::uint64_t inToken)
        {
            if (eraseToken(m_slots, inToken))
            {
                return;
            }

            for (auto& addressed : m_addressed)
            {
                if (eraseToken(addressed.second, inToken))
                {
                    return;
                }
            }
        }

        void Bus::send(const String& inName, const String& inData)
        {
            const auto found = m_slots.find(inName);
            if (found == m_slots.end())
            {
                return;
            }

            const std::vector<Slot> slots = found->second;
            dispatch(slots, inData);
        }

        void Bus::send(const String& inId, const String& inName, const String& inData)
        {
            if (inId.isEmpty())
            {
                send(inName, inData);

                return;
            }

            const auto byId = m_addressed.find(inId);
            if (byId == m_addressed.end())
            {
                return;
            }

            const auto byName = byId->second.find(inName);
            if (byName == byId->second.end())
            {
                return;
            }

            const std::vector<Slot> slots = byName->second;
            dispatch(slots, inData);
        }
    }
}
