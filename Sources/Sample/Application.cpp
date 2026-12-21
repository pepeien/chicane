#include "Sample/Application.hpp"

#include <Chicane/Core/Window/Backend.hpp>
#include <Chicane/Core/Window/Type.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Instance/CreateInfo.hpp>

#include "Sample/Shooter/Game.hpp"

#if defined(CHICANE_EDITOR)
    #include "Editor/Tool.hpp"
#endif

Application::Application(int inArgCount, char* inArgValues[])
    : Chicane::Application(inArgCount, inArgValues)
{
    Chicane::InstanceCreateInfo createInfo;

    // Instance
    createInfo.id             = "Sample";
    createInfo.modules        = getArgPaths("module");

    // Window
    createInfo.window.title   = "Chicane Sample";
    createInfo.window.display = 0;
    createInfo.window.type    = Chicane::WindowType::Windowed;
    createInfo.window.backend = Chicane::WindowBackend::OpenGL;

    // Setup
    createInfo.onSetup = []() { Game::boot(); };

    // Tools
#if defined(CHICANE_EDITOR)
    if (hasArg("editor"))
    {
        getHost().addTool<Editor::Tool>(Editor::Tool::ID);
    }
#endif

    getHost().run(createInfo);
}
