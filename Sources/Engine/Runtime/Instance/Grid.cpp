#include "Chicane/Runtime/Instance/Grid.hpp"

namespace Chicane
{
    InstanceGrid::InstanceGrid()
        : view(nullptr),
          thread({}),
          commandBuffers({}),
          drawables({}),
          writeIndex(0),
          readIndex(1),
          screenX(0),
          screenY(0),
          screenWidth(0),
          screenHeight(0),
          viewTargets(std::make_shared<std::map<String, InstanceViewTargetBinding>>()),
          observable({})
    {
        commandBuffers.resize(2);
    }
}
