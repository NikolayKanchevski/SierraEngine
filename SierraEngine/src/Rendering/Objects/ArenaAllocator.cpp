//
// Created by Nikolay Kanchevski on 22.04.24.
//

#include "ArenaAllocator.h"

namespace SierraEngine
{

    namespace
    {
        constexpr std::string_view VERTEX_BUFFER_NAME = "Vertex Buffer of Arena Allocator";
        constexpr std::string_view STAGING_VERTEX_BUFFER_NAME = "Staging Vertex Buffer of Arena Allocator";

        constexpr std::string_view INDEX_BUFFER_NAME = "Index Buffer of Arena Allocator";
        constexpr std::string_view STAGING_INDEX_BUFFER_NAME = "Staging Index Buffer of Arena Allocator";

        constexpr Sierra::BufferUsage BUFFER_USAGE = Sierra::BufferUsage::SourceMemory | Sierra::BufferUsage::DestinationMemory;
        constexpr Sierra::BufferUsage VERTEX_BUFFER_USAGE = Sierra::BufferUsage::Vertex | BUFFER_USAGE;
        constexpr Sierra::BufferUsage INDEX_BUFFER_USAGE = Sierra::BufferUsage::Index | BUFFER_USAGE;

        constexpr float64 VERTEX_BUFFER_GROWTH_FACTOR = 1.8f;
        constexpr float64 INDEX_BUFFER_GROWTH_FACTOR = VERTEX_BUFFER_GROWTH_FACTOR * 3.6f;
    }

    /* --- CONSTRUCTORS --- */

    ArenaAllocator::ArenaAllocator(const ArenaAllocatorCreateInfo& createInfo)
    {
        vertexBuffer = createInfo.device.CreateBuffer({
            .name = VERTEX_BUFFER_NAME,
            .memorySize = createInfo.initialVertexBufferCapacity * sizeof(Vertex),
            .usage = VERTEX_BUFFER_USAGE,
            .memoryLocation = Sierra::BufferMemoryLocation::VRAM
        });

        indexBuffer = createInfo.device.CreateBuffer({
            .name = INDEX_BUFFER_NAME,
            .memorySize = createInfo.initialIndexBufferCapacity * sizeof(uint32),
            .usage = INDEX_BUFFER_USAGE,
            .memoryLocation = Sierra::BufferMemoryLocation::VRAM
        });
    }

    /* --- POLLING METHODS --- */

    void ArenaAllocator::Bind(const DrawFrame& drawFrame) const
    {
        drawFrame.commandBuffer.BindVertexBuffer(*vertexBuffer, 0);
        drawFrame.commandBuffer.BindIndexBuffer(*indexBuffer, 0);
    }

    MeshView ArenaAllocator::CreateMesh(const DrawFrame& drawFrame, const std::span<const Vertex> vertices, const std::span<const uint32> indices)
    {
        const MeshView mesh
        {
            .vertexOffset = static_cast<uint32>(currentVertexOffset / sizeof(Vertex)),
            .vertexCount = static_cast<uint32>(vertices.size()),
            .indexOffset = static_cast<uint32>(currentIndexOffset / sizeof(uint32)),
            .indexCount = static_cast<uint32>(indices.size())
        };

        // Check if vertex buffer does not have enough space to store new vertices
        if (const size endVertexOffset = currentVertexOffset + vertices.size_bytes(); endVertexOffset >= vertexBuffer->GetMemorySize())
        {
            // Create temporary buffer to house both old and new vertex data
            std::unique_ptr<Sierra::Buffer> stagingBuffer = drawFrame.device.CreateBuffer({
                .name = STAGING_VERTEX_BUFFER_NAME,
                .memorySize = endVertexOffset,
                .usage = VERTEX_BUFFER_USAGE,
                .memoryLocation = Sierra::BufferMemoryLocation::RAM
            });
            stagingBuffer->Write(currentVertexOffset, { reinterpret_cast<const uint8*>(vertices.data()), vertices.size_bytes() });

            // Copy old vertex data to temporary buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*vertexBuffer, { .previousUsage = Sierra::BufferCommandUsage::VertexRead, .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = currentVertexOffset });
            drawFrame.commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .memorySize = currentVertexOffset });
            drawFrame.commandBuffer.CopyBufferToBuffer(*vertexBuffer, *stagingBuffer, { .memorySize = currentVertexOffset });

            // Save old memory size and query old buffer for destruction
            const uint64 oldVertexBufferSize = vertexBuffer->GetMemorySize();
            drawFrame.destructionScheduler.QueueResource(std::move(vertexBuffer));

            // Recreate vertex buffer with more space
            vertexBuffer = drawFrame.device.CreateBuffer({
                .name = VERTEX_BUFFER_NAME,
                .memorySize = glm::max(endVertexOffset, static_cast<size>(static_cast<float64>(oldVertexBufferSize) * VERTEX_BUFFER_GROWTH_FACTOR)),
                .usage = VERTEX_BUFFER_USAGE
            });

            // Copy vertex data over to GPU buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.SynchronizeBufferUsage(*vertexBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.CopyBufferToBuffer(*stagingBuffer, *vertexBuffer, { .memorySize = stagingBuffer->GetMemorySize() });

            // Discard temporary buffer
            drawFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));
            drawFrame.commandBuffer.SynchronizeBufferUsage(*vertexBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::VertexRead, .memorySize = endVertexOffset });
        }
        else
        {
            // Create temporary buffer to house new vertex data
            std::unique_ptr<Sierra::Buffer> stagingBuffer = drawFrame.device.CreateBuffer({
                .name = STAGING_VERTEX_BUFFER_NAME,
                .memorySize = vertices.size_bytes(),
                .usage = Sierra::BufferUsage::SourceMemory,
                .memoryLocation = Sierra::BufferMemoryLocation::RAM
            });
            stagingBuffer->Write(0, { reinterpret_cast<const uint8*>(vertices.data()), vertices.size_bytes() });

            // Copy vertex data over to GPU buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.SynchronizeBufferUsage(*vertexBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .offset = currentVertexOffset, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.CopyBufferToBuffer(*stagingBuffer, *vertexBuffer, { .destinationOffset = currentVertexOffset, .memorySize =  stagingBuffer->GetMemorySize() });

            // Discard temporary buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*vertexBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::VertexRead, .offset = currentVertexOffset, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));
        }
        currentVertexOffset += vertices.size_bytes();

        // Check if index buffer does not have enough space to store new vertices
        if (const size endIndexOffset = currentIndexOffset + indices.size_bytes(); endIndexOffset >= indexBuffer->GetMemorySize())
        {
            // Create temporary buffer to house both old and new index data
            std::unique_ptr<Sierra::Buffer> stagingBuffer = drawFrame.device.CreateBuffer({
                .name = STAGING_INDEX_BUFFER_NAME,
                .memorySize = endIndexOffset,
                .usage = INDEX_BUFFER_USAGE,
                .memoryLocation = Sierra::BufferMemoryLocation::RAM
            });
            stagingBuffer->Write(currentIndexOffset, { reinterpret_cast<const uint8*>(indices.data()), indices.size_bytes() });

            // Copy old index data to temporary buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*indexBuffer, { .previousUsage = Sierra::BufferCommandUsage::IndexRead, .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = currentIndexOffset });
            drawFrame.commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .memorySize = currentIndexOffset });
            drawFrame.commandBuffer.CopyBufferToBuffer(*indexBuffer, *stagingBuffer, { .memorySize = currentIndexOffset });

            // Save old memory size and query old buffer for destruction
            const uint64 oldIndexBufferSize = indexBuffer->GetMemorySize();
            drawFrame.destructionScheduler.QueueResource(std::move(indexBuffer));

            // Recreate index buffer with more space
            indexBuffer = drawFrame.device.CreateBuffer({
                .name = INDEX_BUFFER_NAME,
                .memorySize = glm::max(endIndexOffset, static_cast<size>(static_cast<float64>(oldIndexBufferSize) * INDEX_BUFFER_GROWTH_FACTOR)),
                .usage = INDEX_BUFFER_USAGE
            });

            // Copy index data over to GPU buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.SynchronizeBufferUsage(*indexBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.CopyBufferToBuffer(*stagingBuffer, *indexBuffer, { .memorySize = stagingBuffer->GetMemorySize() });

            // Discard temporary buffer
            drawFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));
            drawFrame.commandBuffer.SynchronizeBufferUsage(*indexBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::IndexRead, .memorySize = endIndexOffset });
        }
        else
        {
            // Create temporary buffer to house new index data
            std::unique_ptr<Sierra::Buffer> stagingBuffer = drawFrame.device.CreateBuffer({
                .name = STAGING_INDEX_BUFFER_NAME,
                .memorySize = indices.size_bytes(),
                .usage = Sierra::BufferUsage::SourceMemory,
                .memoryLocation = Sierra::BufferMemoryLocation::RAM
            });
            stagingBuffer->Write(0, { reinterpret_cast<const uint8*>(indices.data()), indices.size_bytes() });

            // Copy index data over to GPU buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.SynchronizeBufferUsage(*indexBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .offset = currentIndexOffset, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.commandBuffer.CopyBufferToBuffer(*stagingBuffer, *indexBuffer, { .destinationOffset = currentIndexOffset, .memorySize = stagingBuffer->GetMemorySize() });

            // Discard temporary buffer
            drawFrame.commandBuffer.SynchronizeBufferUsage(*indexBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::IndexRead, .offset = currentIndexOffset, .memorySize = stagingBuffer->GetMemorySize() });
            drawFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));
        }
        currentIndexOffset += indices.size_bytes();

        return mesh;
    }

}