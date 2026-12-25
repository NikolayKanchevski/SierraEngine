//
// Created by Nikolay Kanchevski on 28.10.25.
//

#pragma once

namespace Sierra
{

    /* --- CONCEPTS --- */
    template<typename T>
    concept HandleType = std::is_scoped_enum_v<T>;

    template<HandleType HandleType, typename Item = void>
    class HandleManager
    {
    public:
        /* --- TYPE DEFINITIONS --- */
        using ItemEnumerationPredicate = std::function<void(Item&)>;
        using ConstItemEnumerationPredicate = std::function<void(const Item&)>;

        /* --- CONSTRUCTORS --- */
        HandleManager() = default;

        /* --- POLLING METHODS --- */

        template<typename... Args>
        [[nodiscard]] HandleType AddItem(Args&&... args)
        {
            HandleType handle;
            static_cast<void>(AddItem(handle, std::forward<Args>(args)...));
            return handle;
        }

        template<typename... Args>
        Item& AddItem(HandleType& outHandle, Args&&... args)
        {
            if (!freedHandles.empty())
            {
                outHandle = freedHandles.back();
                freedHandles.pop_back();

                return items[std::to_underlying(outHandle)].emplace(std::forward<Args>(args)...);
            }

            outHandle = static_cast<HandleType>(items.size());
            return items.emplace_back().emplace(std::forward<Args>(args)...);
        }

        bool RemoveItem(const HandleType handle)
        {
            if (!ItemExists(handle))
            {
                return false;
            }

            items[std::to_underlying(handle)].reset();
            freedHandles.emplace_back(handle);
            return true;
        }

        void ForEach(const ItemEnumerationPredicate& Predicate)
        {
            for (std::optional<Item>& item : items)
            {
                if (!item.has_value()) continue;
                Predicate(*item);
            }
        }

        void ForEach(const ConstItemEnumerationPredicate& Predicate) const
        {
            for (const std::optional<Item>& item : items)
            {
                if (!item.has_value()) continue;
                Predicate(*item);
            }
        }

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool ItemExists(const HandleType handle) const
        {
            return std::to_underlying(handle) < items.size() && items[std::to_underlying(handle)].has_value();
        }

        [[nodiscard]] Item* GetItem(const HandleType handle)
        {
            if (!ItemExists(handle)) return nullptr;

            std::optional<Item>& item = items[std::to_underlying(handle)];
            if (!item.has_value()) return nullptr;

            return &*item;
        }

        [[nodiscard]] const Item* GetItem(const HandleType handle) const
        {
            if (!ItemExists(handle)) return nullptr;

            const std::optional<Item>& item = items[std::to_underlying(handle)];
            if (!item.has_value()) return nullptr;

            return &*item;
        }

    private:
        std::vector<std::optional<Item>> items = { };
        std::vector<HandleType> freedHandles = { };

    };

    template<HandleType HandleType>
    class HandleManager<HandleType, void>
    {
    public:
        /* --- CONSTRUCTORS --- */
        HandleManager() = default;

        /* --- POLLING METHODS --- */

        [[nodiscard]] HandleType AddItem()
        {
            if (!freedHandles.empty())
            {
                HandleType handle = freedHandles.back();
                freedHandles.pop_back();

                return handle;
            }

            const HandleType handle = static_cast<HandleType>(currentHandle);
            ++currentHandle;

            return handle;
        }

        bool RemoveItem(const HandleType handle)
        {
            if (std::ranges::contains(freedHandles, handle))
            {
                return false;
            }

            freedHandles.push_back(handle);
            return true;
        }

        [[nodiscard]] bool ItemExists(const HandleType handle) const
        {
            return std::to_underlying(handle) < currentHandle && !std::ranges::contains(freedHandles, handle);
        }

    private:
        std::underlying_type_t<HandleType> currentHandle = 0;
        std::vector<HandleType> freedHandles = { };

    };

}