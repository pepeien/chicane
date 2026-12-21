#pragma once

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "Chicane/Core/Event/Observable.hpp"

#include "Chicane/Renderer/Draw/Poly/3D/Command.hpp"
#include "Chicane/Renderer/View/Target.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstanceScene
    {
    public:
        InstanceScene();

    public:
        std::shared_ptr<Scene>                                scene;
        std::vector<std::shared_ptr<Scene>>                   stack;
        std::thread                                           thread;
        std::vector<Renderer::DrawPoly3DCommand>              commandBuffers;
        std::vector<std::vector<Renderer::ViewTargetCommand>> viewTargetBuffers;
        std::atomic<std::size_t>                              writeIndex;
        std::atomic<std::size_t>                              readIndex;
        std::atomic<std::size_t>                              busyIndex;
        EventObservable<std::shared_ptr<Scene>>               observable;
    };
}
