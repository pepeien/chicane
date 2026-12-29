#pragma once

#include <cstdint>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"

namespace Chicane
{
    CH_ENUM(Flags)
    enum class MeshRendering : std::uint8_t
    {
        None           = 0,
        Uncullable     = 1 << 0,
        Depthless      = 1 << 1,
        OwnerVisible   = 1 << 2,
        OwnerInvisible = 1 << 3
    };

    inline constexpr MeshRendering operator|(MeshRendering inLeft, MeshRendering inRight)
    {
        return static_cast<MeshRendering>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr MeshRendering operator&(MeshRendering inLeft, MeshRendering inRight)
    {
        return static_cast<MeshRendering>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline MeshRendering& operator|=(MeshRendering& inLeft, MeshRendering inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline MeshRendering& operator&=(MeshRendering& inLeft, MeshRendering inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr MeshRendering operator~(MeshRendering inValue)
    {
        return static_cast<MeshRendering>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(MeshRendering inFlags, MeshRendering inFlag)
    {
        return (inFlags & inFlag) != MeshRendering::None;
    }

    CHICANE_RUNTIME String toString(MeshRendering inValue);
}
