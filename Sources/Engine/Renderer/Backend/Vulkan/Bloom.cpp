#include "Backend/Vulkan/Bloom.hpp"

#include <algorithm>

#include "Backend/Vulkan/Allocator.hpp"
#include "Backend/Vulkan/Image.hpp"
#include "Backend/Vulkan/Image/CreateInfo.hpp"
#include "Backend/Vulkan/Image/Memory/CreateInfo.hpp"
#include "Backend/Vulkan/Image/View/CreateInfo.hpp"

namespace Chicane
{
    namespace Renderer
    {
        void VulkanBloom::setup(vk::Device          inLogicalDevice,
                                vk::PhysicalDevice  inPhysicalDevice,
                                VulkanAllocator*    inAllocator,
                                vk::Format          inFormat,
                                const vk::Extent2D& inExtent)
        {
            const vk::Extent2D bloomExtent = {std::max(1u, inExtent.width / 2u), std::max(1u, inExtent.height / 2u)};

            for (VulkanImageInfo& image : images)
            {
                image.format = inFormat;
                image.extent = bloomExtent;

                VulkanImageCreateInfo instanceCreateInfo;
                instanceCreateInfo.flags  = vk::ImageCreateFlagBits();
                instanceCreateInfo.width  = bloomExtent.width;
                instanceCreateInfo.height = bloomExtent.height;
                instanceCreateInfo.count  = 1;
                instanceCreateInfo.tiling = vk::ImageTiling::eOptimal;
                instanceCreateInfo.usage  = vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eSampled;
                instanceCreateInfo.format = inFormat;
                instanceCreateInfo.logicalDevice = inLogicalDevice;

                VulkanImageMemoryCreateInfo memoryCreateInfo;
                memoryCreateInfo.properties     = vk::MemoryPropertyFlagBits::eDeviceLocal;
                memoryCreateInfo.logicalDevice  = inLogicalDevice;
                memoryCreateInfo.physicalDevice = inPhysicalDevice;
                memoryCreateInfo.allocator      = inAllocator;
                VulkanImage::init(image, instanceCreateInfo, memoryCreateInfo);

                vk::SamplerCreateInfo samplerCreateInfo;
                samplerCreateInfo.minFilter    = vk::Filter::eLinear;
                samplerCreateInfo.magFilter    = vk::Filter::eLinear;
                samplerCreateInfo.mipmapMode   = vk::SamplerMipmapMode::eLinear;
                samplerCreateInfo.addressModeU = vk::SamplerAddressMode::eClampToEdge;
                samplerCreateInfo.addressModeV = vk::SamplerAddressMode::eClampToEdge;
                samplerCreateInfo.addressModeW = vk::SamplerAddressMode::eClampToEdge;
                samplerCreateInfo.maxLod       = 1.0f;
                image.sampler                  = inLogicalDevice.createSampler(samplerCreateInfo);

                VulkanImageViewCreateInfo viewCreateInfo;
                viewCreateInfo.count         = 1;
                viewCreateInfo.type          = vk::ImageViewType::e2D;
                viewCreateInfo.aspect        = vk::ImageAspectFlagBits::eColor;
                viewCreateInfo.format        = inFormat;
                viewCreateInfo.logicalDevice = inLogicalDevice;
                VulkanImage::initView(image.view, image.instance, viewCreateInfo);
            }
        }

        void VulkanBloom::sDestroyFramebuffer(vk::Device inLogicalDevice, vk::Framebuffer& inFramebuffer)
        {
            if (!inFramebuffer)
            {
                return;
            }

            inLogicalDevice.destroyFramebuffer(inFramebuffer);
            inFramebuffer = nullptr;
        }

        vk::Framebuffer VulkanBloom::sMakeFramebuffer(vk::Device     inLogicalDevice,
                                                      vk::RenderPass inPass,
                                                      vk::ImageView  inView,
                                                      vk::Extent2D   inExtent)
        {
            vk::FramebufferCreateInfo info;
            info.renderPass      = inPass;
            info.attachmentCount = 1;
            info.pAttachments    = &inView;
            info.width           = inExtent.width;
            info.height          = inExtent.height;
            info.layers          = 1;

            return inLogicalDevice.createFramebuffer(info);
        }

        void VulkanBloom::destroy(vk::Device inLogicalDevice)
        {
            sDestroyFramebuffer(inLogicalDevice, extractFramebuffer);
            for (vk::Framebuffer& framebuffer : framebuffers)
            {
                sDestroyFramebuffer(inLogicalDevice, framebuffer);
            }
            sDestroyFramebuffer(inLogicalDevice, compositeFramebuffer);

            for (VulkanImageInfo& image : images)
            {
                if (image.sampler)
                {
                    inLogicalDevice.destroySampler(image.sampler);
                    image.sampler = nullptr;
                }

                if (image.view)
                {
                    inLogicalDevice.destroyImageView(image.view);
                    image.view = nullptr;
                }
                VulkanAllocator::sDestroyImage(image);
            }
        }

        void VulkanBloom::rebuildFramebuffers(vk::Device             inLogicalDevice,
                                              vk::RenderPass         inExtractPass,
                                              vk::RenderPass         inBlurPass,
                                              vk::RenderPass         inCompositePass,
                                              const VulkanImageInfo& inColorImage)
        {
            sDestroyFramebuffer(inLogicalDevice, extractFramebuffer);
            for (vk::Framebuffer& framebuffer : framebuffers)
            {
                sDestroyFramebuffer(inLogicalDevice, framebuffer);
            }
            sDestroyFramebuffer(inLogicalDevice, compositeFramebuffer);

            extractFramebuffer =
                sMakeFramebuffer(inLogicalDevice, inExtractPass, images.at(0).view, images.at(0).extent);
            framebuffers.at(0) = sMakeFramebuffer(inLogicalDevice, inBlurPass, images.at(0).view, images.at(0).extent);
            framebuffers.at(1) = sMakeFramebuffer(inLogicalDevice, inBlurPass, images.at(1).view, images.at(1).extent);
            compositeFramebuffer =
                sMakeFramebuffer(inLogicalDevice, inCompositePass, inColorImage.view, inColorImage.extent);
        }
    }
}
