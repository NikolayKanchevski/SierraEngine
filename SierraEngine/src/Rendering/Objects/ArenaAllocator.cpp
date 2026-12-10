//
// Created by Nikolay Kanchevski on 22.04.24.
//

#include "ArenaAllocator.h"

namespace SierraEngine
{

    namespace
    {
        struct ArenaBufferInfo
        {
            std::string_view name = { };
            std::string_view stagingName = { };
            Sierra::BufferUsage usage = Sierra::BufferUsage::Undefined;
            Sierra::BufferCommandUsage readUsage = Sierra::BufferCommandUsage::None;
        };

        constexpr Sierra::BufferUsage BUFFER_USAGE = Sierra::BufferUsage::SourceMemory | Sierra::BufferUsage::DestinationMemory;
        constexpr f64 BUFFER_GROWTH_FACTOR = 1.8;

        constexpr ArenaBufferInfo VERTEX_BUFFER_INFO
        {
            .name = "Vertex Buffer of Arena Allocator",
            .stagingName = "Staging Vertex Buffer of Arena Allocator",
            .usage = Sierra::BufferUsage::Vertex | BUFFER_USAGE,
            .readUsage = Sierra::BufferCommandUsage::VertexRead
        };

        constexpr ArenaBufferInfo INDEX_BUFFER_INFO
        {
            .name = "Index Buffer of Arena Allocator",
            .stagingName = "Staging Index Buffer of Arena Allocator",
            .usage = Sierra::BufferUsage::Index | BUFFER_USAGE,
            .readUsage = Sierra::BufferCommandUsage::IndexRead
        };

        bool AppendToBuffer(const CommandFrame& commandFrame, std::unique_ptr<Sierra::Buffer>& buffer, const ArenaBufferInfo& bufferInfo, const u64 usedMemorySize, const std::span<const u8> data)
        {
            const u64 endOffset = usedMemorySize + data.size();
            u64 synchronizeOffset = usedMemorySize;

            if (endOffset > buffer->GetMemorySize())
            {
                // Create a larger buffer
                std::unique_ptr<Sierra::Buffer> grownBuffer = nullptr;
                const Sierra::DeviceResult result = commandFrame.device.CreateBuffer({
                    .name = bufferInfo.name,
                    .memorySize = glm::max(endOffset, static_cast<u64>(static_cast<f64>(buffer->GetMemorySize()) * BUFFER_GROWTH_FACTOR)),
                    .usage = bufferInfo.usage,
                    .memoryLocation = Sierra::BufferMemoryLocation::Device
                }, grownBuffer);
                if (result != Sierra::DeviceResult::Success) return false;

                // Copy old data over to it
                if (usedMemorySize > 0)
                {
                    commandFrame.commandBuffer.SynchronizeBufferUsage(*buffer, { .previousUsage = bufferInfo.readUsage, .nextUsage = Sierra::BufferCommandUsage::DeviceRead, .memorySize = usedMemorySize });
                    commandFrame.commandBuffer.SynchronizeBufferUsage(*grownBuffer, { .nextUsage = Sierra::BufferCommandUsage::DeviceWrite, .memorySize = usedMemorySize });
                    commandFrame.commandBuffer.CopyBufferToBuffer(*buffer, *grownBuffer, { .memorySize = usedMemorySize });
                }

                // Replace old buffer, once frames drawing from it are done
                commandFrame.destructionScheduler.QueueResource(std::move(buffer));
                buffer = std::move(grownBuffer);
                synchronizeOffset = 0;
            }

            // Create staging buffer with new data
            std::unique_ptr<Sierra::Buffer> stagingBuffer = nullptr;
            const Sierra::DeviceResult result = commandFrame.device.CreateBuffer({
                .name = bufferInfo.stagingName,
                .memorySize = data.size(),
                .usage = Sierra::BufferUsage::SourceMemory,
                .memoryLocation = Sierra::BufferMemoryLocation::Host
            }, stagingBuffer);
            if (result != Sierra::DeviceResult::Success) return false;
            stagingBuffer->Write(0, data);

            // Copy new data after old one
            commandFrame.commandBuffer.SynchronizeBufferUsage(*buffer, { .nextUsage = Sierra::BufferCommandUsage::DeviceWrite, .offset = usedMemorySize, .memorySize = data.size() });
            commandFrame.commandBuffer.CopyBufferToBuffer(*stagingBuffer, *buffer, { .destinationOffset = usedMemorySize, .memorySize = data.size() });
            commandFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));

            // Make written data readable by draws
            commandFrame.commandBuffer.SynchronizeBufferUsage(*buffer, { .previousUsage = Sierra::BufferCommandUsage::DeviceWrite, .nextUsage = bufferInfo.readUsage, .offset = synchronizeOffset, .memorySize = endOffset - synchronizeOffset });
            return true;
        }
    }

    /* --- CONSTRUCTORS --- */

    ArenaAllocator::ArenaAllocator(const ArenaAllocatorCreateInfo& createInfo)
    {
        APP_THROW_IF(createInfo.device.CreateBuffer({
            .name = VERTEX_BUFFER_INFO.name,
            .memorySize = createInfo.initialVertexBufferCapacity * sizeof(Vertex),
            .usage = VERTEX_BUFFER_INFO.usage,
            .memoryLocation = Sierra::BufferMemoryLocation::Device
        }, vertexBuffer) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create vertex buffer of arena allocator"));

        APP_THROW_IF(createInfo.device.CreateBuffer({
            .name = INDEX_BUFFER_INFO.name,
            .memorySize = createInfo.initialIndexBufferCapacity * sizeof(u32),
            .usage = INDEX_BUFFER_INFO.usage,
            .memoryLocation = Sierra::BufferMemoryLocation::Device
        }, indexBuffer) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError("Could not create index buffer of arena allocator"));
    }

    /* --- POLLING METHODS --- */

    void ArenaAllocator::Update(const CommandFrame& commandFrame)
    {
        // Upload vertices of meshes created since last update, keeping them pending to retry if that fails
        if (!pendingVertices.empty() && AppendToBuffer(commandFrame, vertexBuffer, VERTEX_BUFFER_INFO, static_cast<u64>(uploadedVertexCount) * sizeof(Vertex), { reinterpret_cast<const u8*>(pendingVertices.data()), pendingVertices.size() * sizeof(Vertex) }))
        {
            uploadedVertexCount += static_cast<u32>(pendingVertices.size());
            pendingVertices.clear();
        }

        // Upload their indices
        if (!pendingIndices.empty() && AppendToBuffer(commandFrame, indexBuffer, INDEX_BUFFER_INFO, static_cast<u64>(uploadedIndexCount) * sizeof(u32), { reinterpret_cast<const u8*>(pendingIndices.data()), pendingIndices.size() * sizeof(u32) }))
        {
            uploadedIndexCount += static_cast<u32>(pendingIndices.size());
            pendingIndices.clear();
        }
    }

    void ArenaAllocator::Bind(const CommandFrame& commandFrame) const
    {
        commandFrame.commandBuffer.BindVertexBuffer(*vertexBuffer, 0);
        commandFrame.commandBuffer.BindIndexBuffer(*indexBuffer, 0);
    }

    MeshView ArenaAllocator::CreateMesh(const std::span<const Vertex> vertices, const std::span<const u32> indices)
    {
        if (vertices.empty() || indices.empty())
            return { };

        const MeshView mesh
        {
            .vertexOffset = GetVertexCount(),
            .vertexCount = static_cast<u32>(vertices.size()),
            .indexOffset = GetIndexCount(),
            .indexCount = static_cast<u32>(indices.size())
        };

        // Queue data for upload on next update
        pendingVertices.insert(pendingVertices.end(), vertices.begin(), vertices.end());
        pendingIndices.insert(pendingIndices.end(), indices.begin(), indices.end());

        return mesh;
    }

}
