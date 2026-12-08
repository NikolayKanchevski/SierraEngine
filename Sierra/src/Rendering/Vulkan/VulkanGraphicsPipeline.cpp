//
// Created by Nikolay Kanchevski on 28.12.23.
//

#include "VulkanGraphicsPipeline.h"

#include "VulkanImage.h"
#include "VulkanShader.h"
#include "VulkanRenderPass.h"
#include "VulkanErrorHandler.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    VkCullModeFlags CullModeToVkCullMode(const CullMode cullMode) noexcept
    {
        switch (cullMode)
        {
            case CullMode::None:        break;
            case CullMode::Front:       return VK_CULL_MODE_FRONT_BIT;
            case CullMode::Back:        return VK_CULL_MODE_BACK_BIT;
        }

        return VK_CULL_MODE_NONE;
    }

    VkPolygonMode ShadeModeToVkPolygonMode(const ShadeMode shadeMode) noexcept
    {
        switch (shadeMode)
        {
            case ShadeMode::Fill:           break;
            case ShadeMode::Wireframe:      return VK_POLYGON_MODE_LINE;
        }

        return VK_POLYGON_MODE_FILL;
    }

    VkFrontFace FrontFaceModeToVkFrontFace(const FrontFaceMode frontFaceMode) noexcept
    {
        switch (frontFaceMode)
        {
            case FrontFaceMode::Clockwise:              break;
            case FrontFaceMode::CounterClockwise:       return VK_FRONT_FACE_COUNTER_CLOCKWISE;
        }

        return VK_FRONT_FACE_CLOCKWISE;
    }

    /* --- CONSTRUCTORS --- */

    VulkanGraphicsPipeline::VulkanGraphicsPipeline(const VulkanDevice& givenDevice, const GraphicsPipelineCreateInfo& createInfo)
        : GraphicsPipeline(createInfo), VulkanResource(createInfo.name), device(&givenDevice), pushConstantMemorySize(createInfo.pushConstantMemorySize)
    {
        SR_THROW_IF(createInfo.vertexShader.GetBackendType() != RenderingBackendType::Vulkan, UnexpectedTypeError(SR_FORMAT("Cannot create graphics pipeline [{0}] with vertex shader [{1}], as its backend type differs from [RenderingBackendType::Vulkan]", createInfo.name, createInfo.vertexShader.GetName())));
        const VulkanShader& vulkanVertexShader = static_cast<const VulkanShader&>(createInfo.vertexShader);

        SR_THROW_IF(createInfo.templateRenderPass.GetBackendType() != RenderingBackendType::Vulkan, UnexpectedTypeError(SR_FORMAT("Cannot create graphics pipeline [{0}] with template render pass [{1}], as its backend type differs from [RenderingBackendType::Vulkan]", createInfo.name, createInfo.templateRenderPass.GetName())));
        const VulkanRenderPass& vulkanRenderPass = static_cast<const VulkanRenderPass&>(createInfo.templateRenderPass);

        SR_THROW_IF(createInfo.subpassIndex >= vulkanRenderPass.GetSubpassCount(), ValueOutOfRangeError(SR_FORMAT("Cannot create graphics pipeline [{0}] for invalid subpass [{1}] of template render pass [{2}]", createInfo.name, createInfo.subpassIndex, vulkanRenderPass.GetName()), createInfo.subpassIndex, uint32(0), vulkanRenderPass.GetSubpassCount() - 1));
        const bool hasDepthAttachment = vulkanRenderPass.SubpassHasDepthAttachment(createInfo.subpassIndex);

        // Pipelines of subpasses with inputs bind them as a second set, after the bindless one, so they need a layout of their own (push constants are laid out as in the device's ones)
        if (const VkDescriptorSetLayout inputDescriptorSetLayout = vulkanRenderPass.GetSubpassInputDescriptorSetLayout(createInfo.subpassIndex); inputDescriptorSetLayout != VK_NULL_HANDLE)
        {
            std::array<VkDescriptorSetLayout, 2> descriptorSetLayouts = { };
            descriptorSetLayouts[VulkanResourceTable::BINDLESS_SET] = device->GetResourceTable().GetDescriptorSetLayout();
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
                .setLayoutCount = static_cast<uint32>(descriptorSetLayouts.size()),
                .pSetLayouts = descriptorSetLayouts.data(),
                .pushConstantRangeCount = createInfo.pushConstantMemorySize != 0,
                .pPushConstantRanges = createInfo.pushConstantMemorySize != 0 ? &pushConstantRange : nullptr
            };

            const VkResult result = device->GetFunctionTable().vkCreatePipelineLayout(device->GetVulkanDevice(), &pipelineLayoutCreateInfo, nullptr, &inputPipelineLayout);
            if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create pipeline layout of graphics pipeline [{0}]", createInfo.name));
            device->SetResourceName(inputPipelineLayout, VK_OBJECT_TYPE_PIPELINE_LAYOUT, SR_FORMAT("Pipeline layout of graphics pipeline [{0}]", createInfo.name));
        }

        // Set up shader stages
        std::vector<VkPipelineShaderStageCreateInfo> shaderStages(1 + (createInfo.fragmentShader != nullptr));
        shaderStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        shaderStages[0].module = vulkanVertexShader.GetVulkanShaderModule();
        shaderStages[0].pName = "main";
        if (createInfo.fragmentShader != nullptr)
        {
            SR_THROW_IF(createInfo.fragmentShader->GetBackendType() != RenderingBackendType::Vulkan, UnexpectedTypeError(SR_FORMAT("Cannot create graphics pipeline [{0}] with fragment shader [{1}], as its backend type differs from [RenderingBackendType::Vulkan]", createInfo.name, createInfo.fragmentShader->GetName())));
            const VulkanShader& vulkanFragmentShader = static_cast<const VulkanShader&>(*createInfo.fragmentShader);

            shaderStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            shaderStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
            shaderStages[1].module = vulkanFragmentShader.GetVulkanShaderModule();
            shaderStages[1].pName = "main";
        }

        // Set up vertex attributes
        std::vector<VkVertexInputAttributeDescription> vertexInputAttributes(createInfo.vertexInputs.size());
        for (size i = 0; i < createInfo.vertexInputs.size(); i++)
        {
            vertexInputAttributes[i].binding = 0;
            vertexInputAttributes[i].location = static_cast<uint32>(i);
            vertexInputAttributes[i].offset = static_cast<uint32>(vertexStride);
            switch (createInfo.vertexInputs[i])
            {
                case VertexInput::Int8:          { vertexInputAttributes[i].format = VK_FORMAT_R8_SINT;    vertexStride += 1 * 1; break; }
                case VertexInput::UInt8:         { vertexInputAttributes[i].format = VK_FORMAT_R8_UINT;    vertexStride += 1 * 1; break; }
                case VertexInput::Norm8:         { vertexInputAttributes[i].format = VK_FORMAT_R8_SNORM;   vertexStride += 1 * 1; break; }
                case VertexInput::UNorm8:        { vertexInputAttributes[i].format = VK_FORMAT_R8_UNORM;   vertexStride += 1 * 1; break; }
                case VertexInput::Int16:         { vertexInputAttributes[i].format = VK_FORMAT_R16_SINT;   vertexStride += 1 * 2; break; }
                case VertexInput::UInt16:        { vertexInputAttributes[i].format = VK_FORMAT_R16_UINT;   vertexStride += 1 * 2; break; }
                case VertexInput::Norm16:        { vertexInputAttributes[i].format = VK_FORMAT_R16_SNORM;  vertexStride += 1 * 2; break; }
                case VertexInput::UNorm16:       { vertexInputAttributes[i].format = VK_FORMAT_R16_UNORM;  vertexStride += 1 * 2; break; }
                case VertexInput::Float16:       { vertexInputAttributes[i].format = VK_FORMAT_R16_SFLOAT; vertexStride += 1 * 4; break; }
                case VertexInput::Int32:         { vertexInputAttributes[i].format = VK_FORMAT_R32_SINT;   vertexStride += 1 * 4; break; }
                case VertexInput::UInt32:        { vertexInputAttributes[i].format = VK_FORMAT_R32_UINT;   vertexStride += 1 * 4; break; }
                case VertexInput::Float32:       { vertexInputAttributes[i].format = VK_FORMAT_R32_SFLOAT; vertexStride += 1 * 4; break; }

                case VertexInput::Int8_2D:       { vertexInputAttributes[i].format = VK_FORMAT_R8G8_SINT;     vertexStride += 2 * 1; break; }
                case VertexInput::UInt8_2D:      { vertexInputAttributes[i].format = VK_FORMAT_R8G8_UINT;     vertexStride += 2 * 1; break; }
                case VertexInput::Norm8_2D:      { vertexInputAttributes[i].format = VK_FORMAT_R8G8_SNORM;    vertexStride += 2 * 1; break; }
                case VertexInput::UNorm8_2D:     { vertexInputAttributes[i].format = VK_FORMAT_R8G8_UNORM;    vertexStride += 2 * 1; break; }
                case VertexInput::Int16_2D:      { vertexInputAttributes[i].format = VK_FORMAT_R16G16_SINT;   vertexStride += 2 * 2; break; }
                case VertexInput::UInt16_2D:     { vertexInputAttributes[i].format = VK_FORMAT_R16G16_UINT;   vertexStride += 2 * 2; break; }
                case VertexInput::Norm16_2D:     { vertexInputAttributes[i].format = VK_FORMAT_R16G16_SNORM;  vertexStride += 2 * 2; break; }
                case VertexInput::UNorm16_2D:    { vertexInputAttributes[i].format = VK_FORMAT_R16G16_UNORM;  vertexStride += 2 * 2; break; }
                case VertexInput::Float16_2D:    { vertexInputAttributes[i].format = VK_FORMAT_R16G16_SFLOAT; vertexStride += 2 * 2; break; }
                case VertexInput::Int32_2D:      { vertexInputAttributes[i].format = VK_FORMAT_R32G32_SINT;   vertexStride += 2 * 4; break; }
                case VertexInput::UInt32_2D:     { vertexInputAttributes[i].format = VK_FORMAT_R32G32_UINT;   vertexStride += 2 * 4; break; }
                case VertexInput::Float32_2D:    { vertexInputAttributes[i].format = VK_FORMAT_R32G32_SFLOAT; vertexStride += 2 * 4; break; }

                case VertexInput::Int8_3D:       { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8_SINT;      vertexStride += 3 * 1; break; }
                case VertexInput::UInt8_3D:      { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8_UINT;      vertexStride += 3 * 1; break; }
                case VertexInput::Norm8_3D:      { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8_SNORM;     vertexStride += 3 * 1; break; }
                case VertexInput::UNorm8_3D:     { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8_UNORM;     vertexStride += 3 * 1; break; }
                case VertexInput::Int16_3D:      { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16_SINT;   vertexStride += 3 * 2; break; }
                case VertexInput::UInt16_3D:     { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16_UINT;   vertexStride += 3 * 2; break; }
                case VertexInput::Norm16_3D:     { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16_SNORM;  vertexStride += 3 * 2; break; }
                case VertexInput::UNorm16_3D:    { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16_UNORM;  vertexStride += 3 * 2; break; }
                case VertexInput::Float16_3D:    { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16_SFLOAT; vertexStride += 3 * 2; break; }
                case VertexInput::Int32_3D:      { vertexInputAttributes[i].format = VK_FORMAT_R32G32B32_SINT;   vertexStride += 3 * 4; break; }
                case VertexInput::UInt32_3D:     { vertexInputAttributes[i].format = VK_FORMAT_R32G32B32_UINT;   vertexStride += 3 * 4; break; }
                case VertexInput::Float32_3D:    { vertexInputAttributes[i].format = VK_FORMAT_R32G32B32_SFLOAT; vertexStride += 3 * 4; break; }

                case VertexInput::Int8_4D:       { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8A8_SINT;       vertexStride += 4 * 1; break; }
                case VertexInput::UInt8_4D:      { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8A8_UINT;       vertexStride += 4 * 1; break; }
                case VertexInput::Norm8_4D:      { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8A8_SNORM;      vertexStride += 4 * 1; break; }
                case VertexInput::UNorm8_4D:     { vertexInputAttributes[i].format = VK_FORMAT_R8G8B8A8_UNORM;      vertexStride += 4 * 1; break; }
                case VertexInput::Int16_4D:      { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16A16_SINT;   vertexStride += 4 * 2; break; }
                case VertexInput::UInt16_4D:     { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16A16_UINT;   vertexStride += 4 * 2; break; }
                case VertexInput::Norm16_4D:     { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16A16_SNORM;  vertexStride += 4 * 2; break; }
                case VertexInput::UNorm16_4D:    { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16A16_UNORM;  vertexStride += 4 * 2; break; }
                case VertexInput::Float16_4D:    { vertexInputAttributes[i].format = VK_FORMAT_R16G16B16A16_SFLOAT; vertexStride += 4 * 2; break; }
                case VertexInput::Int32_4D:      { vertexInputAttributes[i].format = VK_FORMAT_R32G32B32A32_SINT;   vertexStride += 4 * 4; break; }
                case VertexInput::UInt32_4D:     { vertexInputAttributes[i].format = VK_FORMAT_R32G32B32A32_UINT;   vertexStride += 4 * 4; break; }
                case VertexInput::Float32_4D:    { vertexInputAttributes[i].format = VK_FORMAT_R32G32B32A32_SFLOAT; vertexStride += 4 * 4; break; }
            }
        }

        // Set up vertex input binding
        const VkVertexInputBindingDescription vertexInputBinding
        {
            .binding = 0,
            .stride = static_cast<uint32>(vertexStride),
            .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
        };

        // Set up how vertex data is sent
        const VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .vertexBindingDescriptionCount = !createInfo.vertexInputs.empty(),
            .pVertexBindingDescriptions = &vertexInputBinding,
            .vertexAttributeDescriptionCount = static_cast<uint32>(vertexInputAttributes.size()),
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

        // Set up rasterization state
        const VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .depthClampEnable = VK_FALSE,
            .rasterizerDiscardEnable = VK_FALSE,
            .polygonMode = ShadeModeToVkPolygonMode(createInfo.shadeMode),
            .cullMode = CullModeToVkCullMode(createInfo.cullMode),
            .frontFace = FrontFaceModeToVkFrontFace(createInfo.frontFaceMode),
            .depthBiasEnable = VK_FALSE,
            .lineWidth = 1.0f
        };

        // Set up multisampling state
        bool enableSampleRateShading = createInfo.sampling != ImageSampling::x1 && device->GetPhysicalDeviceFeatures().sampleRateShading;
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
            .attachmentCount = static_cast<uint32>(colorAttachmentStates.size()),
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
            .dynamicStateCount = static_cast<uint32>(dynamicStates.size()),
            .pDynamicStates = dynamicStates.data()
        };

        // Set up graphics pipeline creation info using all the modules created before
        const VkGraphicsPipelineCreateInfo graphicsPipelineCreateInfo
        {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .stageCount = static_cast<uint32>(shaderStages.size()),
            .pStages = shaderStages.data(),
            .pVertexInputState = &vertexInputStateCreateInfo,
            .pInputAssemblyState = &inputAssemblyStateCreateInfo,
            .pViewportState = &viewportStateCreateInfo,
            .pRasterizationState = &rasterizationStateCreateInfo,
            .pMultisampleState = &multisampleStateCreateInfo,
            .pDepthStencilState = hasDepthAttachment ? &depthStencilStateCreateInfo : nullptr,
            .pColorBlendState = &blendingStateCreateInfo,
            .pDynamicState = &dynamicStateCreateInfo,
            .layout = GetVulkanPipelineLayout(),
            .renderPass = vulkanRenderPass.GetVulkanRenderPass(),
            .subpass = createInfo.subpassIndex,
            .basePipelineHandle = VK_NULL_HANDLE,
            .basePipelineIndex = -1
        };

        // Create pipeline
        const VkResult result = device->GetFunctionTable().vkCreateGraphicsPipelines(device->GetVulkanDevice(), VK_NULL_HANDLE, 1, &graphicsPipelineCreateInfo, nullptr, &pipeline);
        if (result != VK_SUCCESS) HandleVulkanError(result, SR_FORMAT("Could not create graphics pipeline [{0}]", createInfo.name));

        // Set object name
        device->SetResourceName(pipeline, VK_OBJECT_TYPE_PIPELINE, createInfo.name);
    }

    /* --- DESTRUCTOR --- */

    VulkanGraphicsPipeline::~VulkanGraphicsPipeline() noexcept
    {
        device->GetFunctionTable().vkDestroyPipeline(device->GetVulkanDevice(), pipeline, nullptr);
        if (inputPipelineLayout != VK_NULL_HANDLE) device->GetFunctionTable().vkDestroyPipelineLayout(device->GetVulkanDevice(), inputPipelineLayout, nullptr);
    }

}
