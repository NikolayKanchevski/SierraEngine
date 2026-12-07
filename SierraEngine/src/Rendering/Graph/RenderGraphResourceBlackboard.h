//
// Created by Nikolay Kanchevski on 12.2.26.
//

#pragma once

#include <Sierra/src/Core/Base.h>

#include "../../Core/API.h"

namespace SierraEngine
{

    // Holds what tasks hand each other while setting up the graph (such as the images they produce), which stays the same for every execution of it
    class SIERRA_ENGINE_API RenderGraphResourceBlackboard final
    {
    public:
        /* --- CONSTRUCTORS --- */
        RenderGraphResourceBlackboard() = default;

        /* --- POLLING METHODS --- */
        template<typename T>
        T& Add(T value)
        {
            std::shared_ptr<T> entry = std::make_shared<T>(std::move(value));
            entries.insert_or_assign(GetKey<T>(), entry);
            return *entry;
        }

        /* --- GETTER METHODS --- */
        template<typename T>
        [[nodiscard]] const T* Find() const noexcept
        {
            const auto iterator = entries.find(GetKey<T>());
            return iterator != entries.end() ? static_cast<const T*>(iterator->second.get()) : nullptr;
        }

        template<typename T>
        [[nodiscard]] const T& Get() const
        {
            const T* entry = Find<T>();
            APP_THROW_IF(entry == nullptr, Sierra::InvalidOperationError("Cannot get entry of render graph blackboard, as no render task has added one of its type"));
            return *entry;
        }

        /* --- COPY SEMANTICS --- */
        RenderGraphResourceBlackboard(const RenderGraphResourceBlackboard&) = delete;
        RenderGraphResourceBlackboard& operator=(const RenderGraphResourceBlackboard&) = delete;

        /* --- MOVE SEMANTICS --- */
        RenderGraphResourceBlackboard(RenderGraphResourceBlackboard&&) noexcept = default;
        RenderGraphResourceBlackboard& operator=(RenderGraphResourceBlackboard&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~RenderGraphResourceBlackboard() noexcept = default;

    private:
        std::unordered_map<const void*, std::shared_ptr<void>> entries = { };

        // Every type gets a static of its own, whose address identifies it without RTTI
        template<typename T>
        [[nodiscard]] static const void* GetKey() noexcept
        {
            static constexpr char key = 0;
            return &key;
        }

    };

}
