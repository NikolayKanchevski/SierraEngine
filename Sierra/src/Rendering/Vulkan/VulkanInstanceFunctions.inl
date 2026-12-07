//
// Created by Nikolay Kantchevski on 9/28/26.
//

// Every instance-level function, expanded through SR_VULKAN_FUNCTION(name), which must be defined before including this file

#if defined(VK_VERSION_1_0)
    SR_VULKAN_FUNCTION(vkCreateDevice)
    SR_VULKAN_FUNCTION(vkDestroyInstance)
    SR_VULKAN_FUNCTION(vkEnumerateDeviceExtensionProperties)
    SR_VULKAN_FUNCTION(vkEnumerateDeviceLayerProperties)
    SR_VULKAN_FUNCTION(vkEnumeratePhysicalDevices)
    SR_VULKAN_FUNCTION(vkGetDeviceProcAddr)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFeatures)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFormatProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceImageFormatProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceMemoryProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceQueueFamilyProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSparseImageFormatProperties)
#endif
#if defined(VK_VERSION_1_1)
    SR_VULKAN_FUNCTION(vkEnumeratePhysicalDeviceGroups)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalBufferProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalFenceProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalSemaphoreProperties)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFeatures2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFormatProperties2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceImageFormatProperties2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceMemoryProperties2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceProperties2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceQueueFamilyProperties2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSparseImageFormatProperties2)
#endif
#if defined(VK_VERSION_1_3)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceToolProperties)
#endif
#if defined(VK_EXT_acquire_drm_display)
    SR_VULKAN_FUNCTION(vkAcquireDrmDisplayEXT)
    SR_VULKAN_FUNCTION(vkGetDrmDisplayEXT)
#endif
#if defined(VK_EXT_acquire_xlib_display)
    SR_VULKAN_FUNCTION(vkAcquireXlibDisplayEXT)
    SR_VULKAN_FUNCTION(vkGetRandROutputDisplayEXT)
#endif
#if defined(VK_EXT_calibrated_timestamps)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceCalibrateableTimeDomainsEXT)
#endif
#if defined(VK_EXT_debug_report)
    SR_VULKAN_FUNCTION(vkCreateDebugReportCallbackEXT)
    SR_VULKAN_FUNCTION(vkDebugReportMessageEXT)
    SR_VULKAN_FUNCTION(vkDestroyDebugReportCallbackEXT)
#endif
#if defined(VK_EXT_debug_utils)
    SR_VULKAN_FUNCTION(vkCmdBeginDebugUtilsLabelEXT)
    SR_VULKAN_FUNCTION(vkCmdEndDebugUtilsLabelEXT)
    SR_VULKAN_FUNCTION(vkCmdInsertDebugUtilsLabelEXT)
    SR_VULKAN_FUNCTION(vkCreateDebugUtilsMessengerEXT)
    SR_VULKAN_FUNCTION(vkDestroyDebugUtilsMessengerEXT)
    SR_VULKAN_FUNCTION(vkQueueBeginDebugUtilsLabelEXT)
    SR_VULKAN_FUNCTION(vkQueueEndDebugUtilsLabelEXT)
    SR_VULKAN_FUNCTION(vkQueueInsertDebugUtilsLabelEXT)
    SR_VULKAN_FUNCTION(vkSetDebugUtilsObjectNameEXT)
    SR_VULKAN_FUNCTION(vkSetDebugUtilsObjectTagEXT)
    SR_VULKAN_FUNCTION(vkSubmitDebugUtilsMessageEXT)
#endif
#if defined(VK_EXT_direct_mode_display)
    SR_VULKAN_FUNCTION(vkReleaseDisplayEXT)
#endif
#if defined(VK_EXT_directfb_surface)
    SR_VULKAN_FUNCTION(vkCreateDirectFBSurfaceEXT)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceDirectFBPresentationSupportEXT)
#endif
#if defined(VK_EXT_display_surface_counter)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfaceCapabilities2EXT)
#endif
#if defined(VK_EXT_full_screen_exclusive)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfacePresentModes2EXT)
#endif
#if defined(VK_EXT_headless_surface)
    SR_VULKAN_FUNCTION(vkCreateHeadlessSurfaceEXT)
#endif
#if defined(VK_EXT_metal_surface)
    SR_VULKAN_FUNCTION(vkCreateMetalSurfaceEXT)
#endif
#if defined(VK_EXT_sample_locations)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceMultisamplePropertiesEXT)
#endif
#if defined(VK_EXT_tooling_info)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceToolPropertiesEXT)
#endif
#if defined(VK_FUCHSIA_imagepipe_surface)
    SR_VULKAN_FUNCTION(vkCreateImagePipeSurfaceFUCHSIA)
#endif
#if defined(VK_GGP_stream_descriptor_surface)
    SR_VULKAN_FUNCTION(vkCreateStreamDescriptorSurfaceGGP)
#endif
#if defined(VK_KHR_android_surface)
    SR_VULKAN_FUNCTION(vkCreateAndroidSurfaceKHR)
#endif
#if defined(VK_KHR_cooperative_matrix)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR)
#endif
#if defined(VK_KHR_device_group_creation)
    SR_VULKAN_FUNCTION(vkEnumeratePhysicalDeviceGroupsKHR)
#endif
#if defined(VK_KHR_display)
    SR_VULKAN_FUNCTION(vkCreateDisplayModeKHR)
    SR_VULKAN_FUNCTION(vkCreateDisplayPlaneSurfaceKHR)
    SR_VULKAN_FUNCTION(vkGetDisplayModePropertiesKHR)
    SR_VULKAN_FUNCTION(vkGetDisplayPlaneCapabilitiesKHR)
    SR_VULKAN_FUNCTION(vkGetDisplayPlaneSupportedDisplaysKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceDisplayPlanePropertiesKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceDisplayPropertiesKHR)
#endif
#if defined(VK_KHR_external_fence_capabilities)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalFencePropertiesKHR)
#endif
#if defined(VK_KHR_external_memory_capabilities)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalBufferPropertiesKHR)
#endif
#if defined(VK_KHR_external_semaphore_capabilities)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalSemaphorePropertiesKHR)
#endif
#if defined(VK_KHR_fragment_shading_rate)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFragmentShadingRatesKHR)
#endif
#if defined(VK_KHR_get_display_properties2)
    SR_VULKAN_FUNCTION(vkGetDisplayModeProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetDisplayPlaneCapabilities2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceDisplayPlaneProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceDisplayProperties2KHR)
#endif
#if defined(VK_KHR_get_physical_device_properties2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFeatures2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceFormatProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceImageFormatProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceMemoryProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceQueueFamilyProperties2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSparseImageFormatProperties2KHR)
#endif
#if defined(VK_KHR_get_surface_capabilities2)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfaceCapabilities2KHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfaceFormats2KHR)
#endif
#if defined(VK_KHR_performance_query)
    SR_VULKAN_FUNCTION(vkEnumeratePhysicalDeviceQueueFamilyPerformanceQueryCountersKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceQueueFamilyPerformanceQueryPassesKHR)
#endif
#if defined(VK_KHR_surface)
    SR_VULKAN_FUNCTION(vkDestroySurfaceKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfaceCapabilitiesKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfaceFormatsKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfacePresentModesKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSurfaceSupportKHR)
#endif
#if defined(VK_KHR_video_encode_queue)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR)
#endif
#if defined(VK_KHR_video_queue)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceVideoCapabilitiesKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceVideoFormatPropertiesKHR)
#endif
#if defined(VK_KHR_wayland_surface)
    SR_VULKAN_FUNCTION(vkCreateWaylandSurfaceKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceWaylandPresentationSupportKHR)
#endif
#if defined(VK_KHR_win32_surface)
    SR_VULKAN_FUNCTION(vkCreateWin32SurfaceKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceWin32PresentationSupportKHR)
#endif
#if defined(VK_KHR_xcb_surface)
    SR_VULKAN_FUNCTION(vkCreateXcbSurfaceKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceXcbPresentationSupportKHR)
#endif
#if defined(VK_KHR_xlib_surface)
    SR_VULKAN_FUNCTION(vkCreateXlibSurfaceKHR)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceXlibPresentationSupportKHR)
#endif
#if defined(VK_MVK_ios_surface)
    SR_VULKAN_FUNCTION(vkCreateIOSSurfaceMVK)
#endif
#if defined(VK_MVK_macos_surface)
    SR_VULKAN_FUNCTION(vkCreateMacOSSurfaceMVK)
#endif
#if defined(VK_NN_vi_surface)
    SR_VULKAN_FUNCTION(vkCreateViSurfaceNN)
#endif
#if defined(VK_NV_acquire_winrt_display)
    SR_VULKAN_FUNCTION(vkAcquireWinrtDisplayNV)
    SR_VULKAN_FUNCTION(vkGetWinrtDisplayNV)
#endif
#if defined(VK_NV_cooperative_matrix)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceCooperativeMatrixPropertiesNV)
#endif
#if defined(VK_NV_coverage_reduction_mode)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceSupportedFramebufferMixedSamplesCombinationsNV)
#endif
#if defined(VK_NV_external_memory_capabilities)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceExternalImageFormatPropertiesNV)
#endif
#if defined(VK_NV_optical_flow)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceOpticalFlowImageFormatsNV)
#endif
#if defined(VK_QNX_screen_surface)
    SR_VULKAN_FUNCTION(vkCreateScreenSurfaceQNX)
    SR_VULKAN_FUNCTION(vkGetPhysicalDeviceScreenPresentationSupportQNX)
#endif
#if (defined(VK_KHR_device_group) && defined(VK_KHR_surface)) || (defined(VK_KHR_swapchain) && defined(VK_VERSION_1_1))
    SR_VULKAN_FUNCTION(vkGetPhysicalDevicePresentRectanglesKHR)
#endif
