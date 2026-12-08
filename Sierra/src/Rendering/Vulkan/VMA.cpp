//
// Created by Nikolay Kanchevski on 08.12.26.
//

// Implement VMA, which is built as part of its vendor library, so it gets none of Sierra's compiler settings
#define VMA_IMPLEMENTATION
#ifdef VMA_STATS_STRING_ENABLED
    #undef VMA_STATS_STRING_ENABLED
    #define VMA_STATS_STRING_ENABLED 0
#endif
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#include <vk_mem_alloc.h>
