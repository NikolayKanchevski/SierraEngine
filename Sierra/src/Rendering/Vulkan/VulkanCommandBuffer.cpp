//
// Created by Nikolay Kanchevski on 11.12.23.
//

#include "VulkanCommandBuffer.h"

#include <vulkan/vk_enum_string_helper.h>

#include "VulkanImage.h"
#include "VulkanBuffer.h"
#include "VulkanRenderPass.h"
#include "VulkanFramebuffer.h"
#include "VulkanErrors.h"
#include "VulkanResourceTable.h"
#include "VulkanComputePipeline.h"
#include "VulkanGraphicsPipeline.h"
#include "VulkanSwapchainImage.h"
#include "../Shaders/DrawIndirect.slang"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    CommandResult VkResultToCommandResult(const VkResult result)
    {
        switch (result)
        {
            case VK_SUCCESS:                        return CommandResult::Success;
            case VK_ERROR_OUT_OF_HOST_MEMORY:       return CommandResult::InsufficientHostMemory;
            case VK_ERROR_OUT_OF_DEVICE_MEMORY:     return CommandResult::InsufficientDeviceMemory;
            default:                                break;
        }

        return CommandResult::Unknown;
    }

    VkAccessFlags BufferCommandUsageToVkAccessFlags(const BufferCommandUsage bufferCommandUsage)
    {
        switch (bufferCommandUsage)
        {
            case BufferCommandUsage::None:              return VK_ACCESS_NONE;
            case BufferCommandUsage::DeviceRead:        return VK_ACCESS_TRANSFER_READ_BIT;
            case BufferCommandUsage::DeviceWrite:       return VK_ACCESS_TRANSFER_WRITE_BIT;
            case BufferCommandUsage::VertexRead:        return VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT;
            case BufferCommandUsage::IndexRead:         return VK_ACCESS_INDEX_READ_BIT;
            case BufferCommandUsage::IndirectRead:      return VK_ACCESS_INDIRECT_COMMAND_READ_BIT;
            case BufferCommandUsage::GraphicsRead:
            case BufferCommandUsage::ComputeRead:       return VK_ACCESS_SHADER_READ_BIT;
            case BufferCommandUsage::GraphicsWrite:
            case BufferCommandUsage::ComputeWrite:      return VK_ACCESS_SHADER_WRITE_BIT;
            case BufferCommandUsage::HostRead:          return VK_ACCESS_HOST_READ_BIT;
            case BufferCommandUsage::HostWrite:         return VK_ACCESS_HOST_WRITE_BIT;
        }

        std::unreachable();
    }

    VkPipelineStageFlags BufferCommandUsageToVkPipelineStageFlags(const BufferCommandUsage bufferCommandUsage)
    {
        switch (bufferCommandUsage)
        {
            case BufferCommandUsage::None:             return VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            case BufferCommandUsage::VertexRead:
            case BufferCommandUsage::IndexRead:        return VK_PIPELINE_STAGE_VERTEX_INPUT_BIT;
            case BufferCommandUsage::IndirectRead:     return VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT;
            case BufferCommandUsage::DeviceRead:
            case BufferCommandUsage::DeviceWrite:      return VK_PIPELINE_STAGE_TRANSFER_BIT;
            case BufferCommandUsage::GraphicsRead:
            case BufferCommandUsage::GraphicsWrite:    return VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
            case BufferCommandUsage::ComputeRead:
            case BufferCommandUsage::ComputeWrite:     return VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
            case BufferCommandUsage::HostRead:
            case BufferCommandUsage::HostWrite:        return VK_PIPELINE_STAGE_HOST_BIT;
        }

        std::unreachable();
    }

    VkImageLayout ImageCommandUsageToVkLayout(const ImageCommandUsage imageCommandUsage)
    {
        switch (imageCommandUsage)
        {
            case ImageCommandUsage::None:               return VK_IMAGE_LAYOUT_UNDEFINED;
            case ImageCommandUsage::DeviceRead:         return VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            case ImageCommandUsage::DeviceWrite:        return VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            case ImageCommandUsage::ColorRead:
            case ImageCommandUsage::ColorWrite:         return VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            case ImageCommandUsage::DepthRead:          return VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
            case ImageCommandUsage::DepthWrite:         return VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            case ImageCommandUsage::GraphicsRead:
            case ImageCommandUsage::ComputeRead:        return VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            case ImageCommandUsage::GraphicsWrite:
            case ImageCommandUsage::ComputeWrite:
            case ImageCommandUsage::HostRead:
            case ImageCommandUsage::HostWrite:          return VK_IMAGE_LAYOUT_GENERAL;
            case ImageCommandUsage::Present:            return VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        }

        std::unreachable();
    }

    VkAccessFlags ImageCommandUsageToVkAccessFlags(const ImageCommandUsage imageCommandUsage)
    {
        switch (imageCommandUsage)
        {
            case ImageCommandUsage::None:              return VK_ACCESS_NONE;
            case ImageCommandUsage::DeviceRead:        return VK_ACCESS_TRANSFER_READ_BIT;
            case ImageCommandUsage::ColorRead:         return VK_ACCESS_COLOR_ATTACHMENT_READ_BIT;
            case ImageCommandUsage::DepthRead:         return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            case ImageCommandUsage::GraphicsRead:
            case ImageCommandUsage::ComputeRead:       return VK_ACCESS_SHADER_READ_BIT;
            case ImageCommandUsage::HostRead:          return VK_ACCESS_HOST_READ_BIT;

            case ImageCommandUsage::DeviceWrite:       return VK_ACCESS_TRANSFER_WRITE_BIT;
            case ImageCommandUsage::ColorWrite:        return VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            case ImageCommandUsage::DepthWrite:        return VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            case ImageCommandUsage::GraphicsWrite:
            case ImageCommandUsage::ComputeWrite:      return VK_ACCESS_SHADER_WRITE_BIT;
            case ImageCommandUsage::HostWrite:         return VK_ACCESS_HOST_WRITE_BIT;

            case ImageCommandUsage::Present:           return VK_ACCESS_NONE;
        }

        std::unreachable();
    }

    VkPipelineStageFlags ImageCommandUsageToVkPipelineStageFlags(const ImageCommandUsage imageCommandUsage)
    {
        switch (imageCommandUsage)
        {
            case ImageCommandUsage::None:              return VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;

            case ImageCommandUsage::DeviceRead:
            case ImageCommandUsage::DeviceWrite:       return VK_PIPELINE_STAGE_TRANSFER_BIT;

            case ImageCommandUsage::ColorRead:
            case ImageCommandUsage::ColorWrite:        return VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

            case ImageCommandUsage::DepthRead:         return VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
            case ImageCommandUsage::DepthWrite:        return VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;

            case ImageCommandUsage::GraphicsRead:
            case ImageCommandUsage::GraphicsWrite:     return VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;

            case ImageCommandUsage::ComputeRead:
            case ImageCommandUsage::ComputeWrite:      return VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;

            case ImageCommandUsage::HostRead:
            case ImageCommandUsage::HostWrite:         return VK_PIPELINE_STAGE_HOST_BIT;

            case ImageCommandUsage::Present:           return VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanQueue::CreateCommandBuffer(const CommandBufferCreateInfo& createInfo, std::unique_ptr<CommandBuffer>& outCommandBuffer) const
    {
        std::unique_ptr<VulkanCommandBuffer> commandBuffer(new VulkanCommandBuffer());
        commandBuffer->name = createInfo.name;
        commandBuffer->queue = this;

        // Set up pool create info
        const VkCommandPoolCreateInfo commandPoolCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
            .queueFamilyIndex = GetFamily()
        };

        // Create command pool
        if (const VkResult result = device->GetFunctionTable().vkCreateCommandPool(device->GetVulkanDevice(), &commandPoolCreateInfo, nullptr, &commandBuffer->commandPool); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create command buffer [{0}], as creation of command pool failed", createInfo.name));
            return VkResultToDeviceResult(result);
        }
        device->SetResourceName(commandBuffer->commandPool, VK_OBJECT_TYPE_COMMAND_POOL, SR_FORMAT("Command pool of command buffer [{0}]", createInfo.name));

        // Set up allocate info
        const VkCommandBufferAllocateInfo allocateInfo
        {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = commandBuffer->commandPool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1
        };

        // Allocate command buffer
        if (const VkResult result = device->GetFunctionTable().vkAllocateCommandBuffers(device->GetVulkanDevice(), &allocateInfo, &commandBuffer->commandBuffer); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create command buffer [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }
        device->SetResourceName(commandBuffer->commandBuffer, VK_OBJECT_TYPE_COMMAND_BUFFER, createInfo.name);

        // Timestamps are only written if enabled on the device, and the queue supports them (otherwise, timestamp regions are still validated, but never measured)
        const u32 timestampValidBits = device->GetDescription().queueFamilyDescriptions[GetFamily()].timestampValidBits;
        if (device->IsFeatureEnabled(DeviceFeatures::TimestampQueries) && timestampValidBits > 0)
        {
            // Set up query pool create info
            constexpr VkQueryPoolCreateInfo queryPoolCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                .queryType = VK_QUERY_TYPE_TIMESTAMP,
                .queryCount = VulkanCommandBuffer::MAX_TIMESTAMP_QUERY_COUNT
            };

            // Create query pool
            if (const VkResult result = device->GetFunctionTable().vkCreateQueryPool(device->GetVulkanDevice(), &queryPoolCreateInfo, nullptr, &commandBuffer->timestampQueryPool); result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not create command buffer [{0}], as creation of timestamp query pool failed", createInfo.name));
                return VkResultToDeviceResult(result);
            }
            device->SetResourceName(commandBuffer->timestampQueryPool, VK_OBJECT_TYPE_QUERY_POOL, SR_FORMAT("Timestamp query pool of command buffer [{0}]", createInfo.name));

            commandBuffer->timestampPeriod = static_cast<f64>(device->GetDescription().timestampPeriod);
            commandBuffer->timestampMask = timestampValidBits >= 64 ? std::numeric_limits<u64>::max() : (static_cast<u64>(1) << timestampValidBits) - 1;
        }

        commandBuffer->timestampRegionNames.reserve(VulkanCommandBuffer::MAX_TIMESTAMP_REGION_COUNT);
        commandBuffer->timestampRegions.reserve(VulkanCommandBuffer::MAX_TIMESTAMP_REGION_COUNT);

        outCommandBuffer = std::move(commandBuffer);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    CommandResult VulkanCommandBuffer::Begin()
    {
        if (const CommandResult result = CommandBuffer::Begin(); result != CommandResult::Success)
            return result;

        // The previous recording has finished executing by now (as a pending command buffer cannot be begun), so its timestamps are available
        if (const VkResult result = ReadTimestampRegions(); result != VK_SUCCESS)
            return Fail(VkResultToCommandResult(result), "Begin", SR_FORMAT("reading timestamps failed with {0}", string_VkResult(result)));

        // Reset command buffer
        if (const VkResult result = queue->GetDevice().GetFunctionTable().vkResetCommandPool(queue->GetDevice().GetVulkanDevice(), commandPool, 0); result != VK_SUCCESS) return Fail(VkResultToCommandResult(result), "Begin", SR_FORMAT("resetting command pool failed with {0}", string_VkResult(result)));

        // Set up begin info
        constexpr VkCommandBufferBeginInfo beginInfo
        {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
        };

        // Begin command buffer
        if (const VkResult result = queue->GetDevice().GetFunctionTable().vkBeginCommandBuffer(commandBuffer, &beginInfo); result != VK_SUCCESS) return Fail(VkResultToCommandResult(result), "Begin", string_VkResult(result));

        // NOTE: Its completion value is only assigned once submitted (as values must be signalled in the order of submission, which can differ from that of beginning), so until then, it remains that of its previous submission, which has completed
        acquisitionSemaphoreValues.clear();

        // Queries must be reset before being written to again (which is done outside any render pass, as required)
        if (timestampQueryPool != VK_NULL_HANDLE) queue->GetDevice().GetFunctionTable().vkCmdResetQueryPool(commandBuffer, timestampQueryPool, 0, MAX_TIMESTAMP_QUERY_COUNT);

        operations = QueueOperations::None;
        recording = true;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::End()
    {
        if (const CommandResult result = CommandBuffer::End(); result != CommandResult::Success)
        {
            if (recording) Discard();
            return result;
        }

        // End command buffer (which, if it fails, leaves it invalid until it is begun again, so it is no longer recording either way)
        const VkResult result = queue->GetDevice().GetFunctionTable().vkEndCommandBuffer(commandBuffer);

        UnbindComputePipeline();
        currentVertexBuffer = nullptr;
        currentIndexBuffer = nullptr;
        recording = false;

        if (result != VK_SUCCESS) return Fail(VkResultToCommandResult(result), "End", string_VkResult(result));
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo)
    {
        if (const CommandResult result = CommandBuffer::SynchronizeBufferUsage(buffer, synchronizeInfo); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanBuffer = static_cast<const VulkanBuffer&>(buffer);

        // Set up pipeline barrier
        const VkBufferMemoryBarrier pipelineBarrier
        {
            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
            .srcAccessMask = BufferCommandUsageToVkAccessFlags(synchronizeInfo.previousUsage),
            .dstAccessMask = BufferCommandUsageToVkAccessFlags(synchronizeInfo.nextUsage),
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .buffer = vulkanBuffer.GetVulkanBuffer(),
            .offset = synchronizeInfo.offset,
            .size = synchronizeInfo.memorySize
        };

        // Bind barrier
        queue->GetDevice().GetFunctionTable().vkCmdPipelineBarrier(commandBuffer, BufferCommandUsageToVkPipelineStageFlags(synchronizeInfo.previousUsage), BufferCommandUsageToVkPipelineStageFlags(synchronizeInfo.nextUsage), 0, 0, nullptr, 1, &pipelineBarrier, 0, nullptr);

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo)
    {
        if (const CommandResult result = CommandBuffer::SynchronizeImageUsage(image, synchronizeInfo); result != CommandResult::Success)
            return result;

        const VulkanImage& vulkanImage = static_cast<const VulkanImage&>(image);
        WaitForImageAcquisition(vulkanImage);

        // Set up pipeline barrier
        const VkImageMemoryBarrier pipelineBarrier
        {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = ImageCommandUsageToVkAccessFlags(synchronizeInfo.previousUsage),
            .dstAccessMask = ImageCommandUsageToVkAccessFlags(synchronizeInfo.nextUsage),
            .oldLayout = ImageCommandUsageToVkLayout(synchronizeInfo.previousUsage),
            .newLayout = ImageCommandUsageToVkLayout(synchronizeInfo.nextUsage),
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = vulkanImage.GetVulkanImage(),
            .subresourceRange = {
                .aspectMask = vulkanImage.GetVulkanAspectFlags(),
                .baseMipLevel = synchronizeInfo.baseLevel,
                .levelCount = synchronizeInfo.levelCount,
                .baseArrayLayer = synchronizeInfo.baseLayer,
                .layerCount = synchronizeInfo.layerCount
            }
        };

        // Bind barrier
        queue->GetDevice().GetFunctionTable().vkCmdPipelineBarrier(commandBuffer, ImageCommandUsageToVkPipelineStageFlags(synchronizeInfo.previousUsage), ImageCommandUsageToVkPipelineStageFlags(synchronizeInfo.nextUsage), 0, 0, nullptr, 0, nullptr, 1, &pipelineBarrier);

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo)
    {
        if (const CommandResult result = CommandBuffer::CopyBufferToBuffer(sourceBuffer, destinationBuffer, copyInfo); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanSourceBuffer = static_cast<const VulkanBuffer&>(sourceBuffer);
        const VulkanBuffer& vulkanDestinationBuffer = static_cast<const VulkanBuffer&>(destinationBuffer);
        UnbindComputePipeline();

        const VkBufferCopy copyRegion
        {
            .srcOffset = copyInfo.sourceOffset,
            .dstOffset = copyInfo.destinationOffset,
            .size = copyInfo.memorySize
        };

        // Record copy
        WriteTimestampRegionStart();
        queue->GetDevice().GetFunctionTable().vkCmdCopyBuffer(commandBuffer, vulkanSourceBuffer.GetVulkanBuffer(), vulkanDestinationBuffer.GetVulkanBuffer(), 1, &copyRegion);
        operations |= QueueOperations::Transfer;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::CopyBufferToImage(const Buffer& buffer, const Image& image, const BufferToImageCopyInfo& copyInfo)
    {
        if (const CommandResult result = CommandBuffer::CopyBufferToImage(buffer, image, copyInfo); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanSourceBuffer = static_cast<const VulkanBuffer&>(buffer);
        const VulkanImage& vulkanDestinationImage = static_cast<const VulkanImage&>(image);

        WaitForImageAcquisition(vulkanDestinationImage);
        UnbindComputePipeline();

        // Set copy region
        const VkBufferImageCopy copyRegion
        {
            .bufferOffset = copyInfo.sourceOffset,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = vulkanDestinationImage.GetVulkanAspectFlags(),
                .mipLevel = copyInfo.level,
                .baseArrayLayer = copyInfo.layer,
                .layerCount = 1
            },
            .imageOffset = {
                .x = static_cast<i32>(copyInfo.destinationPixelOffset.x),
                .y = static_cast<i32>(copyInfo.destinationPixelOffset.y),
                .z = static_cast<i32>(copyInfo.destinationPixelOffset.z)
            },
            .imageExtent = {
                .width = copyInfo.pixelRange.width,
                .height = copyInfo.pixelRange.height,
                .depth = copyInfo.pixelRange.depth
            }
        };

        // Copy data and change layout
        WriteTimestampRegionStart();
        queue->GetDevice().GetFunctionTable().vkCmdCopyBufferToImage(commandBuffer, vulkanSourceBuffer.GetVulkanBuffer(), vulkanDestinationImage.GetVulkanImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);
        operations |= QueueOperations::Transfer;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::CopyImageToBuffer(const Image& image, const Buffer& buffer, const ImageToBufferCopyInfo& copyInfo)
    {
        if (const CommandResult result = CommandBuffer::CopyImageToBuffer(image, buffer, copyInfo); result != CommandResult::Success)
            return result;

        const VulkanImage& vulkanSourceImage = static_cast<const VulkanImage&>(image);
        const VulkanBuffer& vulkanDestinationBuffer = static_cast<const VulkanBuffer&>(buffer);

        WaitForImageAcquisition(vulkanSourceImage);
        UnbindComputePipeline();

        // Set copy region, with rows tightly packed to the copied width
        const VkBufferImageCopy copyRegion
        {
            .bufferOffset = copyInfo.destinationOffset,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = vulkanSourceImage.GetVulkanAspectFlags(),
                .mipLevel = copyInfo.level,
                .baseArrayLayer = copyInfo.layer,
                .layerCount = 1
            },
            .imageOffset = {
                .x = static_cast<i32>(copyInfo.pixelOffset.x),
                .y = static_cast<i32>(copyInfo.pixelOffset.y),
                .z = static_cast<i32>(copyInfo.pixelOffset.z)
            },
            .imageExtent = {
                .width = copyInfo.pixelRange.width,
                .height = copyInfo.pixelRange.height,
                .depth = copyInfo.pixelRange.depth
            }
        };

        // Record copy, which expects image to have been synchronized for ImageCommandUsage::DeviceRead
        WriteTimestampRegionStart();
        queue->GetDevice().GetFunctionTable().vkCmdCopyImageToBuffer(commandBuffer, vulkanSourceImage.GetVulkanImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, vulkanDestinationBuffer.GetVulkanBuffer(), 1, &copyRegion);
        operations |= QueueOperations::Transfer;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::GenerateMipMapsForImage(const Image& image)
    {
        if (const CommandResult result = CommandBuffer::GenerateMipMapsForImage(image); result != CommandResult::Success)
            return result;

        const VulkanImage& vulkanImage = static_cast<const VulkanImage&>(image);
        WaitForImageAcquisition(vulkanImage);
        UnbindComputePipeline();

        if (vulkanImage.GetLevelCount() == 1)
        {
            SR_WARNING("Did not generate any mip maps for image [{0}], as it only contains a single level.", vulkanImage.GetName());
            return CommandResult::Success;
        }

        WriteTimestampRegionStart();

        // Set up base pipeline barrier
        VkImageMemoryBarrier pipelineBarrier
        {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
            .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
            .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT,
            .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = vulkanImage.GetVulkanImage(),
            .subresourceRange = {
                .aspectMask = vulkanImage.GetVulkanAspectFlags(),
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = image.GetLayerCount()
            }
        };

        // Set up base blit command
        VkImageBlit blit
        {
            .srcSubresource = {
                .aspectMask = vulkanImage.GetVulkanAspectFlags(),
                .baseArrayLayer = 0,
                .layerCount = vulkanImage.GetLayerCount()
            },
            .srcOffsets = { { .x = 0, .y = 0, .z = 0 } },
            .dstSubresource = {
                .aspectMask = vulkanImage.GetVulkanAspectFlags(),
                .baseArrayLayer = 0,
                .layerCount = vulkanImage.GetLayerCount()
            },
            .dstOffsets = { { .x = 0, .y = 0, .z = 0 } }
        };

        for (u32 i = 1; i < image.GetLevelCount(); i++)
        {
            // Prepare former level for blitting from it
            pipelineBarrier.subresourceRange.baseMipLevel = i - 1;
            queue->GetDevice().GetFunctionTable().vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &pipelineBarrier);

            // Set offsets for source level
            blit.srcOffsets[1] = { static_cast<i32>(image.GetWidth() >> (i - 1)), static_cast<i32>(image.GetHeight() >> (i - 1)), 1 };
            blit.srcSubresource.mipLevel = i - 1;

            // Set offsets for destination level
            blit.dstOffsets[1] = { static_cast<i32>(image.GetWidth() >> i), static_cast<i32>(image.GetHeight() >> i), 1 };
            blit.dstSubresource.mipLevel = i;

            // Enqueue blit
            queue->GetDevice().GetFunctionTable().vkCmdBlitImage(commandBuffer, vulkanImage.GetVulkanImage(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, vulkanImage.GetVulkanImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
        }
        operations |= QueueOperations::Transfer;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::PushConstants(const std::span<const u8> buffer)
    {
        if (const CommandResult result = CommandBuffer::PushConstants(buffer); result != CommandResult::Success)
            return result;

        const VkPipelineLayout pipelineLayout = std::holds_alternative<const VulkanGraphicsPipeline*>(currentPipeline) ? std::get<const VulkanGraphicsPipeline*>(currentPipeline)->GetVulkanPipelineLayout() : std::get<const VulkanComputePipeline*>(currentPipeline)->GetVulkanPipelineLayout();
        queue->GetDevice().GetFunctionTable().vkCmdPushConstants(commandBuffer, pipelineLayout, VK_SHADER_STAGE_ALL, 0, static_cast<u32>(buffer.size()), buffer.data());

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer)
    {
        if (const CommandResult result = CommandBuffer::BeginRenderPass(renderPass, framebuffer); result != CommandResult::Success)
            return result;

        const VulkanRenderPass& vulkanRenderPass = static_cast<const VulkanRenderPass&>(renderPass);
        const VulkanFramebuffer& vulkanFramebuffer = static_cast<const VulkanFramebuffer&>(framebuffer);
        UnbindComputePipeline();

        for (const VulkanImage* const swapchainImage : vulkanFramebuffer.GetSwapchainImages())
        {
            WaitForImageAcquisition(*swapchainImage);
        }

        // Set up begin info
        const VkRenderPassBeginInfo renderPassBeginInfo
        {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass = vulkanRenderPass.GetVulkanRenderPass(),
            .framebuffer = vulkanFramebuffer.GetVulkanFramebuffer(),
            .renderArea = {
                .offset = {
                    .x = 0,
                    .y = 0
                },
                .extent = {
                    .width = vulkanFramebuffer.GetWidth(),
                    .height = vulkanFramebuffer.GetHeight()
                }
            },
            .clearValueCount = static_cast<u32>(vulkanFramebuffer.GetVulkanClearValues().size()),
            .pClearValues = vulkanFramebuffer.GetVulkanClearValues().data()
        };

        // Begin render pass
        WriteTimestampRegionStart();
        queue->GetDevice().GetFunctionTable().vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

        // Define viewport
        const VkViewport viewport
        {
            .x = 0,
            .y = static_cast<f32>(renderPassBeginInfo.renderArea.extent.height),
            .width = static_cast<f32>(renderPassBeginInfo.renderArea.extent.width),
            .height = -static_cast<f32>(renderPassBeginInfo.renderArea.extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f
        };

        // Set viewport
        queue->GetDevice().GetFunctionTable().vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

        // Define scissor
        const VkRect2D scissor
        {
            .offset = {
                .x = 0,
                .y = 0
            },
            .extent = {
                .width = renderPassBeginInfo.renderArea.extent.width,
                .height = renderPassBeginInfo.renderArea.extent.height
            }
        };

        // Set scissor
        queue->GetDevice().GetFunctionTable().vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        currentSubpass = 0;
        currentRenderPass = &vulkanRenderPass;
        currentFramebuffer = &vulkanFramebuffer;

        operations |= QueueOperations::Graphics;
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BeginNextSubpass()
    {
        if (const CommandResult result = CommandBuffer::BeginNextSubpass(); result != CommandResult::Success)
            return result;

        queue->GetDevice().GetFunctionTable().vkCmdNextSubpass(commandBuffer, VK_SUBPASS_CONTENTS_INLINE);
        currentSubpass++;

        // Pipelines are created for a single subpass, so the one of the previous subpass cannot be used within this one
        currentPipeline = std::monostate { };

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::EndRenderPass()
    {
        if (const CommandResult result = CommandBuffer::EndRenderPass(); result != CommandResult::Success)
            return result;

        queue->GetDevice().GetFunctionTable().vkCmdEndRenderPass(commandBuffer);

        currentRenderPass = nullptr;
        currentFramebuffer = nullptr;
        currentSubpass = 0;
        currentPipeline = std::monostate { };

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::SetScissor(const u32x4 scissor)
    {
        if (const CommandResult result = CommandBuffer::SetScissor(scissor); result != CommandResult::Success)
            return result;

        // Set up scissor rect
        const VkRect2D scissorRect
        {
            .offset = {
                .x = static_cast<i32>(scissor.x),
                .y = static_cast<i32>(scissor.y)
            },
            .extent = {
                .width = scissor.z,
                .height = scissor.w
            }
        };

        // Apply scissor
        queue->GetDevice().GetFunctionTable().vkCmdSetScissor(commandBuffer, 0, 1, &scissorRect);

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BindPipeline(const GraphicsPipeline& graphicsPipeline)
    {
        if (const CommandResult result = CommandBuffer::BindPipeline(graphicsPipeline); result != CommandResult::Success)
            return result;

        const VulkanGraphicsPipeline& vulkanGraphicsPipeline = static_cast<const VulkanGraphicsPipeline&>(graphicsPipeline);

        // Every resource accessible from shaders lives in the resource table of the device, so it is always bound
        VkDescriptorSet descriptorSet = queue->GetDevice().GetResourceTable().GetDescriptorSet();
        queue->GetDevice().GetFunctionTable().vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanGraphicsPipeline.GetVulkanPipelineLayout(), 0, 1, &descriptorSet, 0, nullptr);

        // Inputs of the current subpass are read through the framebuffer's set for it
        if (vulkanGraphicsPipeline.ReadsSubpassInputs())
        {
            VkDescriptorSet inputDescriptorSet = currentFramebuffer->GetSubpassInputDescriptorSet(currentSubpass);
            queue->GetDevice().GetFunctionTable().vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanGraphicsPipeline.GetVulkanPipelineLayout(), INPUT_ATTACHMENT_SET, 1, &inputDescriptorSet, 0, nullptr);
        }

        queue->GetDevice().GetFunctionTable().vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanGraphicsPipeline.GetVulkanPipeline());
        currentPipeline = &vulkanGraphicsPipeline;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BindVertexBuffer(const Buffer& vertexBuffer, const u64 offset)
    {
        if (const CommandResult result = CommandBuffer::BindVertexBuffer(vertexBuffer, offset); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanVertexBuffer = static_cast<const VulkanBuffer&>(vertexBuffer);

        const std::array<VkDeviceSize, 1> offsets = { offset };
        VkBuffer vkBuffer = vulkanVertexBuffer.GetVulkanBuffer();
        queue->GetDevice().GetFunctionTable().vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vkBuffer, offsets.data());

        currentVertexBuffer = &vulkanVertexBuffer;
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BindIndexBuffer(const Buffer& indexBuffer, const u64 offset)
    {
        if (const CommandResult result = CommandBuffer::BindIndexBuffer(indexBuffer, offset); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanIndexBuffer = static_cast<const VulkanBuffer&>(indexBuffer);
        queue->GetDevice().GetFunctionTable().vkCmdBindIndexBuffer(commandBuffer, vulkanIndexBuffer.GetVulkanBuffer(), offset, VK_INDEX_TYPE_UINT32); // 32-bit indices are required, due to Vulkan shaders enforcing it

        currentIndexBuffer = &vulkanIndexBuffer;
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::Draw(const u32 vertexCount, const u64 vertexOffset, const u32 firstInstance)
    {
        if (const CommandResult result = CommandBuffer::Draw(vertexCount, vertexOffset, firstInstance); result != CommandResult::Success)
            return result;

        const VulkanGraphicsPipeline& currentGraphicsPipeline = *std::get<const VulkanGraphicsPipeline*>(currentPipeline);
        const u64 vertexBufferOffset = vertexOffset * currentGraphicsPipeline.GetVertexStride();
        if (currentVertexBuffer != nullptr && vertexBufferOffset >= currentVertexBuffer->GetMemorySize())
            return Fail(CommandResult::InvalidRange, "Draw");

        queue->GetDevice().GetFunctionTable().vkCmdDraw(commandBuffer, vertexCount, 1, static_cast<u32>(vertexOffset), firstInstance);
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::DrawIndexed(const u32 indexCount, const u64 indexOffset, const u64 vertexOffset, const u32 firstInstance)
    {
        if (const CommandResult result = CommandBuffer::DrawIndexed(indexCount, indexOffset, vertexOffset, firstInstance); result != CommandResult::Success)
            return result;

        const VulkanGraphicsPipeline& currentGraphicsPipeline = *std::get<const VulkanGraphicsPipeline*>(currentPipeline);
        const u64 vertexBufferOffset = vertexOffset * currentGraphicsPipeline.GetVertexStride();
        if (currentVertexBuffer != nullptr && vertexBufferOffset >= currentVertexBuffer->GetMemorySize())
            return Fail(CommandResult::InvalidRange, "DrawIndexed");

        queue->GetDevice().GetFunctionTable().vkCmdDrawIndexed(commandBuffer, indexCount, 1, static_cast<u32>(indexOffset), static_cast<i32>(vertexOffset), firstInstance);
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::DrawIndirect(const Buffer& buffer, const u64 offset, const u32 drawCount)
    {
        static_assert(sizeof(DrawIndirectCommandData) == sizeof(VkDrawIndirectCommand), "Layout of [DrawIndirectCommandData] must match that of [VkDrawIndirectCommand]");

        if (const CommandResult result = CommandBuffer::DrawIndirect(buffer, offset, drawCount); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanBuffer = static_cast<const VulkanBuffer&>(buffer);

        // Draws past the limit of one call are split across several
        const u32 maxDrawIndirectCount = queue->GetDevice().GetLimits().maxDrawIndirectCount;
        for (u32 firstDraw = 0; firstDraw < drawCount; firstDraw += maxDrawIndirectCount)
        {
            const u32 callDrawCount = glm::min(drawCount - firstDraw, maxDrawIndirectCount);
            queue->GetDevice().GetFunctionTable().vkCmdDrawIndirect(commandBuffer, vulkanBuffer.GetVulkanBuffer(), offset + static_cast<u64>(firstDraw) * sizeof(DrawIndirectCommandData), callDrawCount, sizeof(DrawIndirectCommandData));
        }

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::DrawIndexedIndirect(const Buffer& buffer, const u64 offset, const u32 drawCount)
    {
        static_assert(sizeof(DrawIndexedIndirectCommandData) == sizeof(VkDrawIndexedIndirectCommand), "Layout of [DrawIndexedIndirectCommandData] must match that of [VkDrawIndexedIndirectCommand]");

        if (const CommandResult result = CommandBuffer::DrawIndexedIndirect(buffer, offset, drawCount); result != CommandResult::Success)
            return result;

        const VulkanBuffer& vulkanBuffer = static_cast<const VulkanBuffer&>(buffer);

        // Draws past the limit of one call are split across several
        const u32 maxDrawIndirectCount = queue->GetDevice().GetLimits().maxDrawIndirectCount;
        for (u32 firstDraw = 0; firstDraw < drawCount; firstDraw += maxDrawIndirectCount)
        {
            const u32 callDrawCount = glm::min(drawCount - firstDraw, maxDrawIndirectCount);
            queue->GetDevice().GetFunctionTable().vkCmdDrawIndexedIndirect(commandBuffer, vulkanBuffer.GetVulkanBuffer(), offset + static_cast<u64>(firstDraw) * sizeof(DrawIndexedIndirectCommandData), callDrawCount, sizeof(DrawIndexedIndirectCommandData));
        }

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BindPipeline(const ComputePipeline& computePipeline)
    {
        if (const CommandResult result = CommandBuffer::BindPipeline(computePipeline); result != CommandResult::Success)
            return result;

        const VulkanComputePipeline& vulkanComputePipeline = static_cast<const VulkanComputePipeline&>(computePipeline);

        // Every resource accessible from shaders lives in the resource table of the device, so it is always bound
        VkDescriptorSet descriptorSet = queue->GetDevice().GetResourceTable().GetDescriptorSet();
        queue->GetDevice().GetFunctionTable().vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, vulkanComputePipeline.GetVulkanPipelineLayout(), 0, 1, &descriptorSet, 0, nullptr);

        WriteTimestampRegionStart();
        queue->GetDevice().GetFunctionTable().vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, vulkanComputePipeline.GetVulkanPipeline());

        currentPipeline = &vulkanComputePipeline;
        operations |= QueueOperations::Compute;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::Dispatch(const u32x3 workGroupCount)
    {
        if (const CommandResult result = CommandBuffer::Dispatch(workGroupCount); result != CommandResult::Success)
            return result;

        const u32x3 maxWorkGroupCount = queue->GetDevice().GetLimits().maxWorkGroupCount;
        if (workGroupCount.x > maxWorkGroupCount.x || workGroupCount.y > maxWorkGroupCount.y || workGroupCount.z > maxWorkGroupCount.z)
            return Fail(CommandResult::LimitExceeded, "Dispatch");

        queue->GetDevice().GetFunctionTable().vkCmdDispatch(commandBuffer, workGroupCount.x, workGroupCount.y, workGroupCount.z);
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BeginDebugRegion(const std::string_view regionName, const f32x4 color)
    {
        if (const CommandResult result = CommandBuffer::BeginDebugRegion(regionName, color); result != CommandResult::Success)
            return result;

        // Tracked even when unsupported, so that regions are validated the same on every device
        debugRegionBegan = true;

        if (!queue->GetDevice().IsExtensionLoaded(VK_EXT_DEBUG_MARKER_EXTENSION_NAME))
        {
            SR_WARNING("Cannot begin debug region [{0}] within command buffer [{1}], as device [{2}] does not support this feature.", regionName, GetName(), queue->GetDevice().GetName());
            return CommandResult::Success;
        }

        // Set up marker info (with a copy of the name, as views need not be null-terminated)
        const std::string regionNameCopy = std::string(regionName);
        const VkDebugMarkerMarkerInfoEXT markerInfo
        {
            .sType = VK_STRUCTURE_TYPE_DEBUG_MARKER_MARKER_INFO_EXT,
            .pMarkerName = regionNameCopy.c_str(),
            .color = { color.r, color.g, color.b, color.a }
        };

        queue->GetDevice().GetFunctionTable().vkCmdDebugMarkerBeginEXT(commandBuffer, &markerInfo);
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::InsertDebugMarker(const std::string_view markerName, const f32x4 color)
    {
        if (const CommandResult result = CommandBuffer::InsertDebugMarker(markerName, color); result != CommandResult::Success)
            return result;

        if (!queue->GetDevice().IsExtensionLoaded(VK_EXT_DEBUG_MARKER_EXTENSION_NAME))
        {
            SR_WARNING("Cannot insert debug marker [{0}] within command buffer [{1}], as device [{2}] does not support this feature.", markerName, GetName(), queue->GetDevice().GetName());
            return CommandResult::Success;
        }

        // Set up marker info (with a copy of the name, as views need not be null-terminated)
        const std::string markerNameCopy = std::string(markerName);
        const VkDebugMarkerMarkerInfoEXT markerInfo
        {
            .sType = VK_STRUCTURE_TYPE_DEBUG_MARKER_MARKER_INFO_EXT,
            .pMarkerName = markerNameCopy.c_str(),
            .color = { color.r, color.g, color.b, color.a }
        };

        // Bind marker
        queue->GetDevice().GetFunctionTable().vkCmdDebugMarkerInsertEXT(commandBuffer, &markerInfo);
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::EndDebugRegion()
    {
        if (const CommandResult result = CommandBuffer::EndDebugRegion(); result != CommandResult::Success)
            return result;

        debugRegionBegan = false;

        if (!queue->GetDevice().IsExtensionLoaded(VK_EXT_DEBUG_MARKER_EXTENSION_NAME))
        {
            SR_WARNING("Cannot end debug region within command buffer [{0}], as device [{1}] does not support this feature.", GetName(), queue->GetDevice().GetName());
            return CommandResult::Success;
        }

        queue->GetDevice().GetFunctionTable().vkCmdDebugMarkerEndEXT(commandBuffer);
        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::BeginTimestampRegion(const std::string_view regionName)
    {
        if (const CommandResult result = CommandBuffer::BeginTimestampRegion(regionName); result != CommandResult::Success)
            return result;

        // NOTE: Its start is only written once a pass is recorded within it, just as Metal can only sample timestamps at the start of encoders
        UnbindComputePipeline();
        timestampRegionNames.emplace_back(regionName);
        timestampRegionBegan = true;
        timestampRegionStarted = false;

        return CommandResult::Success;
    }

    CommandResult VulkanCommandBuffer::EndTimestampRegion()
    {
        if (const CommandResult result = CommandBuffer::EndTimestampRegion(); result != CommandResult::Success)
            return result;

        // Regions with no pass within them have no start written, so neither is their end, and they are never measured
        if (timestampRegionStarted && timestampQueryPool != VK_NULL_HANDLE)
        {
            const u32 endQuery = static_cast<u32>(timestampRegionNames.size() - 1) * 2 + 1;
            queue->GetDevice().GetFunctionTable().vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, timestampQueryPool, endQuery);
        }

        UnbindComputePipeline();
        timestampRegionBegan = false;
        timestampRegionStarted = false;

        return CommandResult::Success;
    }

    /* --- PRIVATE METHODS --- */

    // Only exists to match Metal, so both backends validate the same
    void VulkanCommandBuffer::UnbindComputePipeline()
    {
        // Metal records compute work in encoders of its own, which end once any other kind of pass is recorded, and its pipeline with them, so it is unbound at the same points here, for both backends to validate the same
        if (std::holds_alternative<const VulkanComputePipeline*>(currentPipeline)) currentPipeline = std::monostate { };
    }

    // Only exists to match Metal, which can only sample timestamps at the start of passes, so region start is written once first pass within it is recorded
    void VulkanCommandBuffer::WriteTimestampRegionStart()
    {
        if (!timestampRegionBegan || timestampRegionStarted) return;
        timestampRegionStarted = true;

        if (timestampQueryPool == VK_NULL_HANDLE) return;
        const u32 startQuery = static_cast<u32>(timestampRegionNames.size() - 1) * 2;
        queue->GetDevice().GetFunctionTable().vkCmdWriteTimestamp(commandBuffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, timestampQueryPool, startQuery);
    }

    void VulkanCommandBuffer::WaitForImageAcquisition(const VulkanImage& image)
    {
        if (!image.IsSwapchainImage())
            return;

        // Only swapchain images are acquired, and the presentation engine may still be reading from them until then
        const VulkanSwapchainImage& swapchainImage = static_cast<const VulkanSwapchainImage&>(image);
        const VulkanSemaphoreValue& acquisitionSemaphoreValue = swapchainImage.GetAcquisitionSemaphoreValue();

        // Only the latest point of every semaphore needs to be waited for TODO:
        const auto iterator = std::ranges::find_if(acquisitionSemaphoreValues, [&acquisitionSemaphoreValue](const VulkanSemaphoreValue& semaphoreValue) -> bool { return semaphoreValue.semaphore == acquisitionSemaphoreValue.semaphore; });
        if (iterator == acquisitionSemaphoreValues.end()) acquisitionSemaphoreValues.emplace_back(acquisitionSemaphoreValue);
        else iterator->value = glm::max(iterator->value, acquisitionSemaphoreValue.value);
    }

    VkResult VulkanCommandBuffer::ReadTimestampRegions()
    {
        timestampRegions.clear();
        if (timestampQueryPool == VK_NULL_HANDLE || timestampRegionNames.empty())
        {
            timestampRegionNames.clear();
            return VK_SUCCESS;
        }

        // Every query is read as a pair of its value and availability, so that regions which were never measured can be skipped
        struct QueryResult
        {
            u64 value = 0;
            u64 available = 0;
        };

        std::array<QueryResult, MAX_TIMESTAMP_QUERY_COUNT> queryResults = { };
        const u32 queryCount = static_cast<u32>(timestampRegionNames.size()) * 2;

        const VkResult result = queue->GetDevice().GetFunctionTable().vkGetQueryPoolResults(queue->GetDevice().GetVulkanDevice(), timestampQueryPool, 0, queryCount, queryCount * sizeof(QueryResult), queryResults.data(), sizeof(QueryResult), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        if (result != VK_SUCCESS && result != VK_NOT_READY)
        {
            timestampRegionNames.clear();
            return result;
        }

        for (size i = 0; i < timestampRegionNames.size(); i++)
        {
            const QueryResult& start = queryResults[i * 2];
            const QueryResult& end = queryResults[i * 2 + 1];
            if (start.available == 0 || end.available == 0) continue;

            // Masking makes the difference correct even if the counter has wrapped around in between
            const u64 tickCount = (end.value - start.value) & timestampMask;
            timestampRegions.push_back({ .name = std::move(timestampRegionNames[i]), .duration = { static_cast<f64>(tickCount) * timestampPeriod / 1'000'000.0 } });
        }

        timestampRegionNames.clear();
        return VK_SUCCESS;
    }

    void VulkanCommandBuffer::Discard()
    {
        // Resetting is allowed while recording, and leaves the command buffer ready to be begun again (failure is caught by the next Begin(), which resets it once more)
        static_cast<void>(queue->GetDevice().GetFunctionTable().vkResetCommandPool(queue->GetDevice().GetVulkanDevice(), commandPool, 0));

        currentSubpass = 0;
        currentRenderPass = nullptr;
        currentFramebuffer = nullptr;
        currentPipeline = std::monostate { };
        currentVertexBuffer = nullptr;
        currentIndexBuffer = nullptr;

        debugRegionBegan = false;
        timestampRegionBegan = false;
        timestampRegionStarted = false;
        timestampRegionNames.clear(); // Discarded regions are never executed, so they must not be read

        recording = false;
    }

    /* --- DESTRUCTOR --- */

    VulkanCommandBuffer::~VulkanCommandBuffer()
    {
        if (timestampQueryPool != VK_NULL_HANDLE) queue->GetDevice().GetFunctionTable().vkDestroyQueryPool(queue->GetDevice().GetVulkanDevice(), timestampQueryPool, nullptr);
        if (commandPool == VK_NULL_HANDLE) return;

        queue->GetDevice().GetFunctionTable().vkFreeCommandBuffers(queue->GetDevice().GetVulkanDevice(), commandPool, 1, &commandBuffer);
        queue->GetDevice().GetFunctionTable().vkDestroyCommandPool(queue->GetDevice().GetVulkanDevice(), commandPool, nullptr);
    }

}
