#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid/Keyframe.hpp"
#include "Chicane/Grid/Rule.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Program
        {
        public:
            static Program parse(const String& inSource);

            void append(const Program& inOther);
            void rebuildIndex();

        public:
            std::vector<Rule>                                      rules;

            std::unordered_map<String, std::vector<std::uint32_t>> byTag;
            std::unordered_map<String, std::vector<std::uint32_t>> byClass;
            std::unordered_map<String, std::vector<std::uint32_t>> byId;
            std::vector<std::uint32_t>                             universal;

            std::unordered_map<String, std::vector<Keyframe>>      keyframes;
        };
    }
}
