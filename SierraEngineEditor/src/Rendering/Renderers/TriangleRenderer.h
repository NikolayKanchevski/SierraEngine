//
// Created by Nikolay Kanchevski on 11.19.26.
//

#pragma once

namespace SierraEngine
{

    struct TriangleRendererCreateInfo
    {
        const Sierra::Device& device;

        const Sierra::Shader& vertexShader;
        const Sierra::Shader& fragmentShader;
    };

    class TriangleRenderer final : public RenderGraphRenderer
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit TriangleRenderer(const TriangleRendererCreateInfo& createInfo);

        /* --- COPY SEMANTICS --- */
        TriangleRenderer(const TriangleRenderer&) = delete;
        TriangleRenderer& operator=(const TriangleRenderer&) = delete;

        /* --- MOVE SEMANTICS --- */
        TriangleRenderer(TriangleRenderer&&) noexcept = default;
        TriangleRenderer& operator=(TriangleRenderer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~TriangleRenderer() noexcept override = default;

    };

}
