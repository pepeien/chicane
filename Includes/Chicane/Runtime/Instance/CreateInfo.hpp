#pragma once

#include <functional>
#include <vector>

#include "Chicane/Core/FileSystem/Path.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Window/Settings.hpp"

#include "Chicane/Renderer/Settings.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstanceCreateInfo
    {
    public:
        // Application
        String                        id = String::sEmpty();

        // Modules
        std::vector<FileSystem::Path> modules = {};

        // Window
        WindowSettings                window = {};

        // Renderer
        Renderer::Settings            renderer = {};

        // Callbacks
        std::function<void()>         onSetup = nullptr;
        std::function<void()>         onFrame = nullptr;
    };
}