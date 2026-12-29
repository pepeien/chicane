#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Core/Reflection.hpp"

namespace Chicane
{

    CH_ENUM(Flags)

    enum class InstructorFlags : std::uint8_t
    {
        None      = 0,
        PathDirty = 1 << 0
    };

    inline constexpr InstructorFlags operator|(InstructorFlags inLeft, InstructorFlags inRight)
    {
        return static_cast<InstructorFlags>(static_cast<std::uint8_t>(inLeft) | static_cast<std::uint8_t>(inRight));
    }

    inline constexpr InstructorFlags operator&(InstructorFlags inLeft, InstructorFlags inRight)
    {
        return static_cast<InstructorFlags>(static_cast<std::uint8_t>(inLeft) & static_cast<std::uint8_t>(inRight));
    }

    inline InstructorFlags& operator|=(InstructorFlags& inLeft, InstructorFlags inRight)
    {
        inLeft = inLeft | inRight;

        return inLeft;
    }

    inline InstructorFlags& operator&=(InstructorFlags& inLeft, InstructorFlags inRight)
    {
        inLeft = inLeft & inRight;

        return inLeft;
    }

    inline constexpr InstructorFlags operator~(InstructorFlags inValue)
    {
        return static_cast<InstructorFlags>(~static_cast<std::uint8_t>(inValue));
    }

    inline constexpr bool has(InstructorFlags inFlags, InstructorFlags inFlag)
    {
        return (inFlags & inFlag) != InstructorFlags::None;
    }

    CHICANE_RUNTIME String toString(InstructorFlags inValue);
}
