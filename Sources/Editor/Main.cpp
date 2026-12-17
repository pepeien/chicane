#include "Main.hpp"

#include <Chicane/Core/Log.hpp>
#include <Chicane/Core/Window/Backend.hpp>
#include <Chicane/Core/Window/Type.hpp>
#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene.hpp>

#include "Editor/Tool.hpp"

class Standalone : public Chicane::Application
{
public:
    Standalone(int inArgCount, char* inArgValues[])
        : Chicane::Application(inArgCount, inArgValues)
    {
        Chicane::InstanceCreateInfo createInfo;
        createInfo.window.title   = "Chicane Editor";
        createInfo.window.display = 0;
        createInfo.window.type    = Chicane::WindowType::WindowedBorderless;
        createInfo.window.backend = Chicane::WindowBackend::Vulkan;

        getHost().addTool<Editor::Tool>(Editor::Tool::ID);

        getHost().run(createInfo);
    }
};

int main(int argc, char* argv[])
{
    try
    {
        Standalone application(argc, argv);
    }
    catch (const std::exception& e)
    {
        Chicane::Log::critical(e.what());

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
