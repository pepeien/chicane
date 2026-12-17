#include "Sample/Shooter/Game.hpp"

#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Runtime/Instance.hpp>

#include "Sample/Shooter/Scene.hpp"

namespace Game
{
    void boot()
    {
        Chicane::Application::sInstance().getHost().setScene<Scene>();
    }
}
