#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <thread>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Mailbox.hpp"
#include "Chicane/Core/Script/Bus.hpp"
#include "Chicane/Core/Script/Queue.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Director.hpp"
#include "Chicane/Runtime/Scene/Script.hpp"

namespace Chicane
{
    class Instance;

    struct CHICANE_RUNTIME SceneRuntime
    {
    public:
        Instance*                      instance = nullptr;
        Script::Queue                  fromViews;
        std::unique_ptr<Director>      director;
        int                            deferredLoads = 0;
        FileSystem::Path               filepath;
        std::atomic<std::thread::id>   owner;
        Mailbox<std::function<void()>> mutations;
        Script::Bus                    bus;
        std::unique_ptr<SceneScript>   script;
    };
}
