#pragma once

#include <unordered_map>

#include "Chicane/Core/Hash.hpp"
#include "Chicane/Core/Hash/Subject.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Resource/Flags.hpp"
#include "Chicane/Renderer/Draw/Resource/Hashes.hpp"

namespace Chicane
{
    namespace Renderer
    {
        template <typename Data, typename Seed>
        struct DrawResource
        {
        public:
            inline bool isDirty() const { return has(m_flags, DrawResourceFlags::Dirty); }
            inline bool isVolatile() const { return has(m_flags, DrawResourceFlags::Volatile); }
            inline void markAsDirty() { m_flags |= DrawResourceFlags::Dirty; }
            inline void markAsClean() { m_flags &= ~DrawResourceFlags::Dirty; }
            inline void setIsVolatile(bool bInIsVolatile)
            {
                if (bInIsVolatile)
                {
                    m_flags |= DrawResourceFlags::Volatile;

                    return;
                }

                m_flags &= ~DrawResourceFlags::Volatile;
            }

        protected:
            inline Draw::Id findHash(
                const Data* inData, std::uint32_t inDataSize, const Seed* inSeed, std::uint32_t inSeedSize
            )
            {
                return findHash(hash(inData, inDataSize, inSeed, inSeedSize));
            }
            inline Draw::Id findHash(Hash::Value inValue)
            {
                const auto& found = m_hashes.find(inValue);

                if (found == m_hashes.end())
                {
                    return Draw::InvalidId;
                }

                return found->second;
            }
            inline void addHash(
                const Data*   inData,
                std::uint32_t inDataSize,
                const Seed*   inSeed,
                std::uint32_t inSeedSize,
                Draw::Id      inId
            )
            {
                addHash(hash(inData, inDataSize, inSeed, inSeedSize), inId);
            }
            inline void addHash(Hash::Value inValue, Draw::Id inId)
            {
                if (findHash(inValue) > Draw::InvalidId)
                {
                    return;
                }

                m_hashes.emplace(inValue, inId);

                markAsDirty();
            }
            inline Hash::Value hash(
                const Data* inData, std::uint32_t inDataSize, const Seed* inSeed, std::uint32_t inSeedSize
            )
            {
                Hash::Subject data;
                data.data = inData;
                data.size = inDataSize;

                Hash::Subject seed;
                seed.data = inSeed;
                seed.size = inSeedSize;

                return Hash::generate(data, seed);
            }
            void clearHashes() { m_hashes.clear(); }

        private:
            // Flags
            DrawResourceFlags     m_flags = DrawResourceFlags::None;

            // Hash
            DrawResourceHashTable m_hashes = {};
        };
    }
}