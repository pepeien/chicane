#include "Chicane/Runtime/Script/Types.hpp"

#include "Chicane/Core/Script/Types.hpp"

#include "Types/Value.hpp"

namespace Chicane
{
    namespace Types
    {
        void bind(lua_State* inState)
        {
            Script::Types::setLive(&pushLiveAny, &pushLiveHandle, &readLive);
            Script::Types::bind(inState);
        }
    }
}
