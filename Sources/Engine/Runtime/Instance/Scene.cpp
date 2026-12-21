#include "Chicane/Runtime/Instance/Scene.hpp"

namespace Chicane
{
    InstanceScene::InstanceScene()
        : scene(nullptr),
          thread({}),
          commandBuffers({}),
          viewTargetBuffers({}),
          writeIndex(0),
          readIndex(1),
          busyIndex(3),
          observable({})
    {
        commandBuffers.resize(3);
        viewTargetBuffers.resize(3);
        busyIndex.store(commandBuffers.size(), std::memory_order_relaxed);
    }
}
