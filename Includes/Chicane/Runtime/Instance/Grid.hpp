#pragma once

#include <atomic>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "Chicane/Core/Event/Observable.hpp"

#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/View.hpp"

#include "Chicane/Renderer/Draw/Poly/2D/Command.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Instance/ViewTargetBinding.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstanceGrid
    {
    public:
        InstanceGrid();

    public:
        std::shared_ptr<Grid::View>                                        view;
        std::mutex                                                         scriptMutex;
        std::vector<Grid::View*>                                           scriptViews;
        std::thread                                                        thread;
        std::vector<Renderer::DrawPoly2DCommand>                           commandBuffers;
        std::vector<Grid::Component*>                                      drawables;
        std::atomic<std::size_t>                                           writeIndex;
        std::atomic<std::size_t>                                           readIndex;
        std::atomic<std::uint32_t>                                         screenX;
        std::atomic<std::uint32_t>                                         screenY;
        std::atomic<std::uint32_t>                                         screenWidth;
        std::atomic<std::uint32_t>                                         screenHeight;
        std::shared_ptr<const std::map<String, InstanceViewTargetBinding>> viewTargets;
        EventObservable<std::shared_ptr<Grid::View>>                       observable;
    };
}
