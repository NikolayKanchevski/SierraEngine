//
// Created by Nikolay Kanchevski on 27.01.24.
//

#include "MetalComputePipeline.h"

#include "MetalShader.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateComputePipeline(const ComputePipelineCreateInfo& createInfo, std::unique_ptr<ComputePipeline>& outComputePipeline) const
    {
        if (const DeviceResult result = Device::CreateComputePipeline(createInfo, outComputePipeline); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalComputePipeline> computePipeline(new MetalComputePipeline());
        computePipeline->name = createInfo.name;

        const MetalShader& metalComputeShader = static_cast<const MetalShader&>(createInfo.computeShader);
        computePipeline->workGroupSize = metalComputeShader.GetWorkGroupSize();

        // Allocate pipeline descriptor
        const MTLComputePipelineDescriptor* const computePipelineDescriptor = [[MTLComputePipelineDescriptor alloc] init];
        SetResourceName(computePipelineDescriptor, createInfo.name);

        // Mark bindless buffer as immutable
        [[[computePipelineDescriptor buffers] objectAtIndexedSubscript: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];
        [[[computePipelineDescriptor buffers] objectAtIndexedSubscript: MetalResourceTable::PUSH_CONSTANT_INDEX] setMutability: MTLMutabilityImmutable];

        // Create pipeline
        NSError* error = nil;
        computePipeline->computePipelineState = [GetMetalDevice() newComputePipelineStateWithFunction: metalComputeShader.GetEntryFunction() error: &error];
        [computePipelineDescriptor release];

        if (error != nil)
        {
            SR_ERROR("Could not create compute pipeline [{0}]", createInfo.name);
            return DeviceResult::Unknown;
        }

        outComputePipeline = std::move(computePipeline);
        return DeviceResult::Success;
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalComputePipeline::GetName() const
    {
        return { computePipelineState.label.UTF8String, computePipelineState.label.length };
    }

    /* --- DESTRUCTOR --- */

    MetalComputePipeline::~MetalComputePipeline()
    {
        [computePipelineState release];
    }

}