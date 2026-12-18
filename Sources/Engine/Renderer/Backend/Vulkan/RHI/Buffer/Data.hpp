#pragma once

#include "Chicane/Renderer.hpp"
#include "Backend/Vulkan/Buffer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER VulkanRHIBufferData
        {
        public:
            bool                 bIsHost  = false;
            bool                 bIsOwned = true;
            VulkanBuffer         buffer   = {};
            vk::DeviceSize       size     = 0;
            vk::BufferUsageFlags usage    = {};
            void*                mapped   = nullptr;
        };
    }
}
