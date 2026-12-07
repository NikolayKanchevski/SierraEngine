//
// Created by Nikolay Kanchevski on 12.4.26.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../../Core/API.h"

namespace SierraEngine
{

    class SIERRA_ENGINE_API RenderGraphExecutionBlackboard final
    {
    public:
        /* --- CONSTANTS --- */
        constexpr static uint32 MAX_ENTRY_COUNT = 8;

        /* --- CONSTRUCTORS --- */
        RenderGraphExecutionBlackboard() = default;

        /* --- POLLING METHODS --- */
        template<typename T>
        void Set(const T& value)
        {
            const std::span<Entry> setEntries = GetEntries();
            if (const auto iterator = std::ranges::find(setEntries, GetKey<T>(), &Entry::key); iterator != setEntries.end())
            {
                iterator->value = &value;
                return;
            }

            APP_THROW_IF(entryCount >= MAX_ENTRY_COUNT, Sierra::InvalidOperationError(SR_FORMAT("Cannot set entry of render graph execution blackboard, as it already holds the maximum of [{0}] entries", MAX_ENTRY_COUNT)));
            entries[entryCount++] = { .key = GetKey<T>(), .value = &value };
        }

        template<typename T>
        void Set(const T&&) = delete;

        /* --- GETTER METHODS --- */
        template<typename T>
        [[nodiscard]] const T* Find() const noexcept
        {
            const std::span<const Entry> setEntries = GetEntries();

            const auto iterator = std::ranges::find(setEntries, GetKey<T>(), &Entry::key);
            return iterator != setEntries.end() ? static_cast<const T*>(iterator->value) : nullptr;
        }

        template<typename T>
        [[nodiscard]] const T& Get() const
        {
            const T* entry = Find<T>();
            APP_THROW_IF(entry == nullptr, Sierra::InvalidOperationError("Cannot get entry of render graph execution blackboard, as the renderer has not set one of its type"));
            return *entry;
        }

        /* --- COPY SEMANTICS --- */
        RenderGraphExecutionBlackboard(const RenderGraphExecutionBlackboard&) = delete;
        RenderGraphExecutionBlackboard& operator=(const RenderGraphExecutionBlackboard&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderGraphExecutionBlackboard(RenderGraphExecutionBlackboard&&) noexcept = default;
        RenderGraphExecutionBlackboard& operator=(RenderGraphExecutionBlackboard&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderGraphExecutionBlackboard() noexcept = default;

    private:
        struct Entry
        {
            const void* key = nullptr;
            const void* value = nullptr;
        };

        std::array<Entry, MAX_ENTRY_COUNT> entries = { };
        uint32 entryCount = 0;

        [[nodiscard]] std::span<Entry> GetEntries() noexcept { return { entries.data(), entryCount }; }
        [[nodiscard]] std::span<const Entry> GetEntries() const noexcept { return { entries.data(), entryCount }; }

        // Every type gets a static of its own, whose address identifies it without RTTI
        template<typename T>
        [[nodiscard]] static const void* GetKey() noexcept
        {
            static constexpr char key = 0;
            return &key;
        }

    };

}
