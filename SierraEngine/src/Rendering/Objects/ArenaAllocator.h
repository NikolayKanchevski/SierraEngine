//
// Created by Nikolay Kanchevski on 22.04.24.
//

#pragma once

#include <SierraEngine/src/Rendering/CommandFrame.h>

#include "../Primitives/MeshView.h"
#include "../Primitives/Vertex.h"

namespace SierraEngine
{

    struct ArenaAllocatorCreateInfo
    {
        const Sierra::Device& device;
        uint32 initialVertexBufferCapacity = 4096;
        uint32 initialIndexBufferCapacity = 8192;
    };

    class SIERRA_ENGINE_API ArenaAllocator final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit ArenaAllocator(const ArenaAllocatorCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Update(const CommandFrame& commandFrame);
        void Bind(const CommandFrame& commandFrame) const;
        [[nodiscard]] MeshView CreateMesh(std::span<const Vertex> vertices, std::span<const uint32> indices);

        /* --- GETTER METHODS --- */
        [[nodiscard]] uint32 GetVertexCount() const noexcept { return uploadedVertexCount + static_cast<uint32>(pendingVertices.size()); }
        [[nodiscard]] const Sierra::Buffer& GetVertexBuffer() const noexcept { return *vertexBuffer; }

        [[nodiscard]] uint32 GetIndexCount() const noexcept { return uploadedIndexCount + static_cast<uint32>(pendingIndices.size()); }
        [[nodiscard]] const Sierra::Buffer& GetIndexBuffer() const noexcept { return *indexBuffer; }

        /* --- COPY SEMANTICS --- */
        ArenaAllocator(const ArenaAllocator&) = delete;
        ArenaAllocator& operator=(const ArenaAllocator&) = delete;

        /* --- MOVE SEMANTICS --- */
        ArenaAllocator(ArenaAllocator&&) noexcept = default;
        ArenaAllocator& operator=(ArenaAllocator&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~ArenaAllocator() noexcept = default;

    private:
        uint32 uploadedVertexCount = 0;
        std::vector<Vertex> pendingVertices = { };
        std::unique_ptr<Sierra::Buffer> vertexBuffer = nullptr;

        uint32 uploadedIndexCount = 0;
        std::vector<uint32> pendingIndices = { };
        std::unique_ptr<Sierra::Buffer> indexBuffer = nullptr;

    };

}
