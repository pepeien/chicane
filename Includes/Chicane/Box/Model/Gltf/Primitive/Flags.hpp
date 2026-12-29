#pragma once

#include <cstdint>

#include "Chicane/Box.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{
    namespace Box
    {
        namespace ModelGltf
        {
            CH_ENUM(Flags)
            enum class PrimitiveFlags : std::uint8_t
            {
                None        = 0,
                HasNormals  = 1 << 0,
                HasUvs      = 1 << 1,
                HasTangents = 1 << 2
            };

            inline constexpr PrimitiveFlags operator|(PrimitiveFlags inLeft, PrimitiveFlags inRight)
            {
                return static_cast<PrimitiveFlags>(
                    static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight)
                );
            }

            inline constexpr PrimitiveFlags operator&(PrimitiveFlags inLeft, PrimitiveFlags inRight)
            {
                return static_cast<PrimitiveFlags>(
                    static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight)
                );
            }

            inline PrimitiveFlags& operator|=(PrimitiveFlags& inLeft, PrimitiveFlags inRight)
            {
                inLeft = inLeft | inRight;

                return inLeft;
            }

            inline PrimitiveFlags& operator&=(PrimitiveFlags& inLeft, PrimitiveFlags inRight)
            {
                inLeft = inLeft & inRight;

                return inLeft;
            }

            inline constexpr PrimitiveFlags operator~(PrimitiveFlags inValue)
            {
                return static_cast<PrimitiveFlags>(~static_cast<std::uint8_t>(inValue));
            }

            inline constexpr bool has(PrimitiveFlags inFlags, PrimitiveFlags inFlag)
            {
                return (inFlags & inFlag) != PrimitiveFlags::None;
            }
        }
    }

    CHICANE_BOX String toString(Box::ModelGltf::PrimitiveFlags inValue);
}
