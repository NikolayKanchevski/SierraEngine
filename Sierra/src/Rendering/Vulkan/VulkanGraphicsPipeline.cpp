//
// Created by Nikolay Kanchevski on 28.12.23.
//

#include "VulkanGraphicsPipeline.h"

#include "VulkanImage.h"
#include "VulkanShader.h"
#include "VulkanRenderPass.h"
#include "VulkanErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkCullModeFlags CullModeToVkCullMode(const CullMode cullMode)
    {
        switch (cullMode)
        {
            case CullMode::None:        break;
            case CullMode::Front:       return VK_CULL_MODE_FRONT_BIT;
            case CullMode::Back:        return VK_CULL_MODE_BACK_BIT;
        }

        return VK_CULL_MODE_NONE;
    }

    VkPolygonMode ShadeModeToVkPolygonMode(const ShadeMode shadeMode)
    {
        switch (shadeMode)
        {
            case ShadeMode::Fill:           break;
            case ShadeMode::Wireframe:      return VK_POLYGON_MODE_LINE;
        }

        return VK_POLYGON_MODE_FILL;
    }

    VkFrontFace FrontFaceModeToVkFrontFace(const FrontFaceMode frontFaceMode)
    {
        switch (frontFaceMode)
        {
            case FrontFaceMode::Clockwise:              break;
            case FrontFaceMode::CounterClockwise:       return VK_FRONT_FACE_COUNTER_CLOCKWISE;
        }

        return VK_FRONT_FACE_CLOCKWISE;
    }

    namespace
    {
        [[nodiscard]] VkFormat VertexInputToVkFormat(const VertexInput vertexInput)
        {
            switch (vertexInput)
            {
                case VertexInput::Int8:          return VK_FORMAT_R8_SINT;
                case VertexInput::UInt8:         return VK_FORMAT_R8_UINT;
                case VertexInput::Norm8:         return VK_FORMAT_R8_SNORM;
                case VertexInput::UNorm8:        return VK_FORMAT_R8_UNORM;
                case VertexInput::Int16:         return VK_FORMAT_R16_SINT;
                case VertexInput::UInt16:        return VK_FORMAT_R16_UINT;
                case VertexInput::Norm16:        return VK_FORMAT_R16_SNORM;
                case VertexInput::UNorm16:       return VK_FORMAT_R16_UNORM;
                case VertexInput::Float16:       return VK_FORMAT_R16_SFLOAT;
                case VertexInput::Int32:         return VK_FORMAT_R32_SINT;
                case VertexInput::UInt32:        return VK_FORMAT_R32_UINT;
                case VertexInput::Float32:       return VK_FORMAT_R32_SFLOAT;

                case VertexInput::Int8_2D:       return VK_FORMAT_R8G8_SINT;
                case VertexInput::UInt8_2D:      return VK_FORMAT_R8G8_UINT;
                case VertexInput::Norm8_2D:      return VK_FORMAT_R8G8_SNORM;
                case VertexInput::UNorm8_2D:     return VK_FORMAT_R8G8_UNORM;
                case VertexInput::Int16_2D:      return VK_FORMAT_R16G16_SINT;
                case VertexInput::UInt16_2D:     return VK_FORMAT_R16G16_UINT;
                case VertexInput::Norm16_2D:     return VK_FORMAT_R16G16_SNORM;
                case VertexInput::UNorm16_2D:    return VK_FORMAT_R16G16_UNORM;
                case VertexInput::Float16_2D:    return VK_FORMAT_R16G16_SFLOAT;
                case VertexInput::Int32_2D:      return VK_FORMAT_R32G32_SINT;
                case VertexInput::UInt32_2D:     return VK_FORMAT_R32G32_UINT;
                case VertexInput::Float32_2D:    return VK_FORMAT_R32G32_SFLOAT;

                case VertexInput::Int8_3D:       return VK_FORMAT_R8G8B8_SINT;
                case VertexInput::UInt8_3D:      return VK_FORMAT_R8G8B8_UINT;
                case VertexInput::Norm8_3D:      return VK_FORMAT_R8G8B8_SNORM;
                case VertexInput::UNorm8_3D:     return VK_FORMAT_R8G8B8_UNORM;
                case VertexInput::Int16_3D:      return VK_FORMAT_R16G16B16_SINT;
                case VertexInput::UInt16_3D:     return VK_FORMAT_R16G16B16_UINT;
                case VertexInput::Norm16_3D:     return VK_FORMAT_R16G16B16_SNORM;
                case VertexInput::UNorm16_3D:    return VK_FORMAT_R16G16B16_UNORM;
                case VertexInput::Float16_3D:    return VK_FORMAT_R16G16B16_SFLOAT;
                case VertexInput::Int32_3D:      return VK_FORMAT_R32G32B32_SINT;
                case VertexInput::UInt32_3D:     return VK_FORMAT_R32G32B32_UINT;
                case VertexInput::Float32_3D:    return VK_FORMAT_R32G32B32_SFLOAT;

                case VertexInput::Int8_4D:       return VK_FORMAT_R8G8B8A8_SINT;
                case VertexInput::UInt8_4D:      return VK_FORMAT_R8G8B8A8_UINT;
                case VertexInput::Norm8_4D:      return VK_FORMAT_R8G8B8A8_SNORM;
                case VertexInput::UNorm8_4D:     return VK_FORMAT_R8G8B8A8_UNORM;
                case VertexInput::Int16_4D:      return VK_FORMAT_R16G16B16A16_SINT;
                case VertexInput::UInt16_4D:     return VK_FORMAT_R16G16B16A16_UINT;
                case VertexInput::Norm16_4D:     return VK_FORMAT_R16G16B16A16_SNORM;
                case VertexInput::UNorm16_4D:    return VK_FORMAT_R16G16B16A16_UNORM;
                case VertexInput::Float16_4D:    return VK_FORMAT_R16G16B16A16_SFLOAT;
                case VertexInput::Int32_4D:      return VK_FORMAT_R32G32B32A32_SINT;
                case VertexInput::UInt32_4D:     return VK_FORMAT_R32G32B32A32_UINT;
                case VertexInput::Float32_4D:    return VK_FORMAT_R32G32B32A32_SFLOAT;
            }

            std::unreachable();
        }
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult VulkanDevice::CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo, std::unique_ptr<GraphicsPipeline>& outGraphicsPipeline) const
    {
        if (const DeviceResult result = Device::CreateGraphicsPipeline(createInfo, outGraphicsPipeline); result != DeviceResult::Success)
            return result;

        std::unique_ptr<VulkanGraphicsPipeline> graphicsPipeline(new VulkanGraphicsPipeline());
        graphicsPipeline->name = createInfo.name;
        graphicsPipeline->device = this;
        graphicsPipeline->pushConstantMemorySize = createInfo.pushConstantMemorySize;

        const VulkanShader& vulkanVertexShader = static_cast<const VulkanShader&>(createInfo.vertexShader);

        const VulkanRenderPass& vulkanRenderPass = static_cast<const VulkanRenderPass&>(createInfo.templateRenderPass);

        const bool hasDepthAttachment = vulkanRenderPass.SubpassHasDepthAttachment(createInfo.subpassIndex);

        // Pipelines of subpasses with inputs bind them as a second set, after the bindless one, so they need a layout of their own (push constants are laid out as in the device's ones)
        if (const VkDescriptorSetLayout inputDescriptorSetLayout = vulkanRenderPass.GetSubpassInputDescriptorSetLayout(createInfo.subpassIndex); inputDescriptorSetLayout != VK_NULL_HANDLE)
        {
            std::array<VkDescriptorSetLayout, 2> descriptorSetLayouts = { };
            descriptorSetLayouts[VulkanResourceTable::BINDLESS_SET] = GetResourceTable().GetDescriptorSetLayout();
            descriptorSetLayouts[VulkanResourceTable::INPUT_ATTACHMENT_SET] = inputDescriptorSetLayout;

            const VkPushConstantRange pushConstantRange
            {
                .stageFlags = VK_SHADER_STAGE_ALL,
                .offset = 0,
                .size = createInfo.pushConstantMemorySize
            };

            const VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
                .setLayoutCount = static_cast<u32>(descriptorSetLayouts.size()),
                .pSetLayouts = descriptorSetLayouts.data(),
                .pushConstantRangeCount = createInfo.pushConstantMemorySize != 0,
                .pPushConstantRanges = createInfo.pushConstantMemorySize != 0 ? &pushConstantRange : nullptr
            };

            if (const VkResult result = GetFunctionTable().vkCreatePipelineLayout(GetVulkanDevice(), &pipelineLayoutCreateInfo, nullptr, &graphicsPipeline->inputPipelineLayout); result != VK_SUCCESS)
            {
                HandleVulkanResult(result, SR_FORMAT("Could not create pipeline layout of graphics pipeline [{0}]", createInfo.name));
                return VkResultToDeviceResult(result);
            }
            SetResourceName(graphicsPipeline->inputPipelineLayout, VK_OBJECT_TYPE_PIPELINE_LAYOUT, SR_FORMAT("Pipeline layout of graphics pipeline [{0}]", createInfo.name));
        }

        // Set up shader stages
        std::vector<VkPipelineShaderStageCreateInfo> shaderStages(1 + (createInfo.fragmentShader != nullptr));
        shaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        shaderStages[0].module = vulkanVertexShader.GetVulkanShaderModule();
        shaderStages[0].pName = "main";
        if (createInfo.fragmentShader != nullptr)
        {
            const VulkanShader& vulkanFragmentShader = static_cast<const VulkanShader&>(*createInfo.fragmentShader);

            shaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
            shaderStages[1].module = vulkanFragmentShader.GetVulkanShaderModule();
            shaderStages[1].pName = "main";
        }

        // Set up vertex attributes
        u32 vertexStride = 0;
        std::vector<VkVertexInputAttributeDescription> vertexInputAttributes(createInfo.vertexInputs.size());
        for (size i = 0; i < createInfo.vertexInputs.size(); i++)
        {
            const VertexInput vertexInput = createInfo.vertexInputs[i];
            VkVertexInputAttributeDescription& attribute = vertexInputAttributes[i];

            attribute.binding = 0;
            attribute.location = static_cast<u32>(i);
            attribute.format = VertexInputToVkFormat(vertexInput);
            attribute.offset = vertexStride;

            vertexStride += VertexInputToMemorySize(vertexInput);
        }

        for (const VertexInput vertexInput : createInfo.vertexInputPadding)
        {
            vertexStride += VertexInputToMemorySize(vertexInput);
        }

        // Set up vertex input binding
        const VkVertexInputBindingDescription vertexInputBinding
        {
            .binding = 0,
            .stride = static_cast<u32>(vertexStride),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
        };

        // Set up how vertex data is sent
        const VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .vertexBindingDescriptionCount = !createInfo.vertexInputs.empty(),
            .pVertexBindingDescriptions = &vertexInputBinding,
            .vertexAttributeDescriptionCount = static_cast<u32>(vertexInputAttributes.size()),
            .pVertexAttributeDescriptions = vertexInputAttributes.data()
        };

        // Set up input assembly state
        constexpr VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
            .primitiveRestartEnable = VK_FALSE
        };

        // Set up viewport state
        constexpr VkPipelineViewportStateCreateInfo viewportStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .viewportCount = 1,
            .pViewports = nullptr,
            .scissorCount = 1,
            .pScissors = nullptr
        };

        ShadeMode shadeMode = createInfo.preferredShadeMode;
        if (shadeMode == ShadeMode::Wireframe && !IsFeatureEnabled(DeviceFeatures::WireframeShading))
        {
            SR_WARNING("Cannot create Graphics Pipeline [{0}] using [ShadeMode::Wireframe], as device [{1}] does not have [DeviceFeatures::WireframeShading] enabled, or it is unsupported", createInfo.name, GetName());
            shadeMode = ShadeMode::Fill;
        }

        // Set up rasterization state
        const VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .depthClampEnable = VK_FALSE,
            .rasterizerDiscardEnable = VK_FALSE,
            .polygonMode = ShadeModeToVkPolygonMode(shadeMode),
            .cullMode = CullModeToVkCullMode(createInfo.cullMode),
            .frontFace = FrontFaceModeToVkFrontFace(createInfo.frontFaceMode),
            .depthBiasEnable = VK_FALSE,
            .lineWidth = 1.0f
        };

        // Set up multisampling state
        const bool enableSampleRateShading = createInfo.sampling != ImageSampling::x1 && GetDescription().features.sampleRateShading;
        const VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = ImageSamplingToVkSampleCountFlags(createInfo.sampling),
            .sampleShadingEnable = enableSampleRateShading, // Support of sampling here should not matter, as long as render pass' attachments are of a valid one
            .minSampleShading = enableSampleRateShading ? 0.2f : 1.0f,
            .pSampleMask = nullptr,
            .alphaToCoverageEnable = VK_FALSE,
            .alphaToOneEnable = VK_FALSE
        };

        // Set up combined depth and stencil state
        const VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
            .depthTestEnable = hasDepthAttachment,
            .depthWriteEnable = vulkanRenderPass.SubpassWritesDepthAttachment(createInfo.subpassIndex),
            .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
            .depthBoundsTestEnable = VK_FALSE,
            .stencilTestEnable = VK_FALSE,
            .minDepthBounds = 0.0f,
            .maxDepthBounds = 1.0f
        };

        // Set up attachment color blending state
        const VkPipelineColorBlendAttachmentState blendingAttachmentState
        {
            .blendEnable = createInfo.blendMode != BlendMode::None,
            .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .colorBlendOp = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .alphaBlendOp = VK_BLEND_OP_ADD,
            .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
        };
        std::vector<VkPipelineColorBlendAttachmentState> colorAttachmentStates(vulkanRenderPass.GetSubpassColorAttachmentCount(createInfo.subpassIndex), blendingAttachmentState);

        // Set up color blending state
        const VkPipelineColorBlendStateCreateInfo blendingStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .logicOpEnable = VK_FALSE,
            .logicOp = VK_LOGIC_OP_COPY,
            .attachmentCount = static_cast<u32>(colorAttachmentStates.size()),
            .pAttachments = colorAttachmentStates.data()
        };

        // Define dynamic states to use
        constexpr std::array dynamicStates
        {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };

        // Set up dynamic states
        const VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = static_cast<u32>(dynamicStates.size()),
            .pDynamicStates = dynamicStates.data()
        };

        // Set up graphics pipeline creation info using all the modules created before
        const VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .stageCount = static_cast<u32>(shaderStages.size()),
            .pStages = shaderStages.data(),
            .pVertexInputState = &vertexInputStateCreateInfo,
            .pInputAssemblyState = &inputAssemblyStateCreateInfo,
            .pViewportState = &viewportStateCreateInfo,
            .pRasterizationState = &rasterizationStateCreateInfo,
            .pMultisampleState = &multisampleStateCreateInfo,
            .pDepthStencilState = hasDepthAttachment ? &depthStencilStateCreateInfo : nullptr,
            .pColorBlendState = &blendingStateCreateInfo,
            .pDynamicState = &dynamicStateCreateInfo,
            .layout = graphicsPipeline->GetVulkanPipelineLayout(),
            .renderPass = vulkanRenderPass.GetVulkanRenderPass(),
            .subpass = createInfo.subpassIndex,
            .basePipelineHandle = VK_NULL_HANDLE,
            .basePipelineIndex = -1
        };

        // Create pipeline
        if (const VkResult result = GetFunctionTable().vkCreateGraphicsPipelines(GetVulkanDevice(), VK_NULL_HANDLE, 1, &graphicsPipelineCreateInfo, nullptr, &graphicsPipeline->pipeline); result != VK_SUCCESS)
        {
            HandleVulkanResult(result, SR_FORMAT("Could not create graphics pipeline [{0}]", createInfo.name));
            return VkResultToDeviceResult(result);
        }

        // Set object name
        SetResourceName(graphicsPipeline->pipeline, VK_OBJECT_TYPE_PIPELINE, createInfo.name);

        graphicsPipeline->vertexStride = vertexStride;
        outGraphicsPipeline = std::move(graphicsPipeline);
        return DeviceResult::Success;
    }

    /* --- DESTRUCTOR --- */

    VulkanGraphicsPipeline::~VulkanGraphicsPipeline()
    {
        device->GetFunctionTable().vkDestroyPipeline(device->GetVulkanDevice(), pipeline, nullptr);
        if (inputPipelineLayout != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroyPipelineLayout(device->GetVulkanDevice(), inputPipelineLayout, nullptr);
    }

}
