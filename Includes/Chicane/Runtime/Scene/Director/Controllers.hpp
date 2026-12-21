#pragma once

#include <map>
#include <memory>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Controller.hpp"

namespace Chicane
{
    using DirectorControllerMap = std::map<String, std::unique_ptr<Controller>>;
}
