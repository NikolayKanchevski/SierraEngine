//
// Created by Nikolay Kanchevski on 28.12.23.
//

#include "MetalShader.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateShader(const ShaderCreateInfo& createInfo, std::unique_ptr<Shader>& outShader) const
    {
        if (const DeviceResult result = Device::CreateShader(createInfo, outShader); result != DeviceResult::Success)
            return result;

        std::unique_ptr<MetalShader> shader(new MetalShader());
        shader->name = createInfo.name;
        shader->workGroupSize = createInfo.workGroupSize;

        // Compile library from source (the version must match the one the source was translated to)
        NSString* const source = [[NSString alloc] initWithBytes: createInfo.code.data() length: createInfo.code.size() encoding: NSUTF8StringEncoding];
        MTLCompileOptions* const compileOptions = [[MTLCompileOptions alloc] init];
        [compileOptions setLanguageVersion: MTLLanguageVersion3_0];

        NSError* error = nil;
        const id<MTLLibrary> library = [GetMetalDevice() newLibraryWithSource: source options: compileOptions error: &error];
        [compileOptions release];
        [source release];

        if (library == nil)
        {
            SR_ERROR("Could not create shader [{0}], as its Metal source could not be compiled: {1}", createInfo.name, error != nil ? error.localizedDescription.UTF8String : "Unknown error");
            return DeviceResult::InvalidCreateInfo;
        }

        // Load entry point
        shader->entryFunction = [library newFunctionWithName: @"main0"];
        [library release];

        if (shader->entryFunction == nil)
        {
            SR_ERROR("Could not create shader [{0}], as its Metal source has no entry point [main0]", createInfo.name);
            return DeviceResult::InvalidCreateInfo;
        }
        SetResourceName(shader->entryFunction, SR_FORMAT("Entry function of shader [{0}]", createInfo.name));

        outShader = std::move(shader);
        return DeviceResult::Success;
    }

    /* --- GETTER METHODS --- */

    std::string_view MetalShader::GetName() const
    {
        return { [entryFunction.label UTF8String], [entryFunction.label length] };
    }

    /* --- DESTRUCTOR --- */

    MetalShader::~MetalShader()
    {
        [entryFunction release];
    }

}
