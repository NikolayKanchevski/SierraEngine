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
            const auto entry = std::make_shared<T>(std::move(value));
            if (const auto iterator = std::ranges::find(entries, GetKey<T>(), &Entry::key); iterator != entries.end()) iterator->value = entry;
            else entries.push_back({ .key = GetKey<T>(), .value = entry });

            return *entry;
        }

        /* --- GETTER METHODS --- */
        template<typename T>
        [[nodiscard]] const T* Find() const
        {
            const auto iterator = std::ranges::find(entries, GetKey<T>(), &Entry::key);
            return iterator != entries.end() ? static_cast<const T*>(iterator->value.get()) : nullptr;
        }

    private:
        // Only a handful of entries are ever added, so a linear search through them beats hashing
        struct Entry
        {
            const void* key = nullptr;
            std::shared_ptr<void> value = nullptr;
        };
        std::vector<Entry> entries = { };

        // Every type gets a static of its own, whose address identifies it without RTTI
        template<typename T>
        [[nodiscard]] static const void* GetKey()
        {
            static constexpr char key = 0;
            return &key;
        }

    };

}
