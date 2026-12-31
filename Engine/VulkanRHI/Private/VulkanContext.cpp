#include "VulkanContext.h"

#include <Quest/Platform/Vulkan.h>

#include <algorithm>
#include <optional>
#include <span>
#include <string_view>

namespace Quest
{
    namespace
    {
#ifdef QUEST_VULKAN_VALIDATION
        constexpr bool RequestValidation = true;
#else
        constexpr bool RequestValidation = false;
#endif

        constexpr const char* ValidationLayer = "VK_LAYER_KHRONOS_validation";

        constexpr const char* DeviceExtensions[] = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };

        VKAPI_ATTR VkBool32 VKAPI_CALL OnVulkanMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
            VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
        {
            if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
                QUEST_ERROR(LogVulkan, "{}", data->pMessage);
            else
                QUEST_WARN(LogVulkan, "{}", data->pMessage);

            return VK_FALSE;
        }

        bool HasLayer(std::string_view name)
        {
            const auto layers = EnumerateVulkan<VkLayerProperties>(vkEnumerateInstanceLayerProperties);
            return std::ranges::any_of(layers, [name](const auto& layer)
            {
                return name == layer.layerName;
            });
        }

        bool HasDeviceExtensions(VkPhysicalDevice physicalDevice)
        {
            const auto availableExtensions = EnumerateVulkan<VkExtensionProperties>(vkEnumerateDeviceExtensionProperties, physicalDevice, nullptr);
            return std::ranges::all_of(DeviceExtensions, [&availableExtensions](std::string_view name)
            {
                return std::ranges::any_of(availableExtensions, [name](const auto& extension)
                {
                    return name == extension.extensionName;
                });
            });
        }

        // Find a queue family for both draw and present
        std::optional<uint32_t> FindGraphicsQueueFamily(VkInstance instance, VkPhysicalDevice physicalDevice)
        {
            const auto families = EnumerateVulkan<VkQueueFamilyProperties>(vkGetPhysicalDeviceQueueFamilyProperties, physicalDevice);

            for (uint32_t i = 0; i < families.size(); i++)
            {
                const bool canDraw = families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT;
                if (canDraw && SupportsVulkanPresentation(instance, physicalDevice, i))
                    return i;
            }
            return std::nullopt;
        }

        // Higher score is beefier device (hopefully...)
        int ScoreDeviceType(VkPhysicalDeviceType type)
        {
            switch (type)
            {
                case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:      return 4;
                case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:    return 3;
                case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:       return 2;
                default:                                        return 1;
            }
        }
    }

    std::unique_ptr<VulkanContext> VulkanContext::Create()
    {
        std::unique_ptr<VulkanContext> context(new VulkanContext());

        // If any of these fail, the context destructor cleans up the rest
        if (!context->CreateInstance() || !context->PickPhysicalDevice() || !context->CreateDevice() || !context->CreateAllocator())
            return nullptr;
        return context;
    }

    VulkanContext::~VulkanContext()
    {
        if (allocator)
            vmaDestroyAllocator(allocator);
        if (device)
            vkDestroyDevice(device, nullptr);
        if (debugMessenger)
            vkDestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
        if (instance)
            vkDestroyInstance(instance, nullptr);
    }

    bool VulkanContext::CreateInstance()
    {
        // Finds the Vulkan loader from the graphics driver
        if (!QUEST_VK_CHECK(volkInitialize()))
            return false;

        const std::span<const char* const> platformExtensions = GetVulkanInstanceExtensions();
        if (platformExtensions.empty())
            return false;

        std::vector<const char*> instanceExtensions(platformExtensions.begin(), platformExtensions.end());
        std::vector<const char*> instanceLayers;

        const bool useValidation = RequestValidation && HasLayer(ValidationLayer);
        if (useValidation)
        {
            instanceLayers.push_back(ValidationLayer);
            instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        } else if (RequestValidation)
        {
            QUEST_WARN(LogVulkan, "Validation is off because {} was not found. Is the Vulkan SDK installed?", ValidationLayer);
        }

        const VkDebugUtilsMessengerCreateInfoEXT messengerInfo {
            .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
            .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
            .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
            .pfnUserCallback = OnVulkanMessage,
        };

        const VkApplicationInfo applicationInfo {
            .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
            .pApplicationName = "Quest Application",
            .applicationVersion = VK_MAKE_API_VERSION(0, 0, 1, 0),
            .pEngineName = "QuestEngine",
            .engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0),
            .apiVersion = VulkanAPIVersion,
        };

        const VkInstanceCreateInfo instanceInfo {
            .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
            // Covers vkCreateInstance and vkDestroyInstance, when debugMessenger doesn't exist
            .pNext = useValidation ? &messengerInfo : nullptr,
            .pApplicationInfo = &applicationInfo,
            .enabledLayerCount = static_cast<uint32_t>(instanceLayers.size()),
            .ppEnabledLayerNames = instanceLayers.data(),
            .enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size()),
            .ppEnabledExtensionNames = instanceExtensions.data(),
        };

        if (!QUEST_VK_CHECK(vkCreateInstance(&instanceInfo, nullptr, &instance)))
            return false;

        // Load the functions that use instance
        volkLoadInstance(instance);

        if (useValidation)
            return QUEST_VK_CHECK(vkCreateDebugUtilsMessengerEXT(instance, &messengerInfo, nullptr, &debugMessenger));

        return true;
    }

    bool VulkanContext::PickPhysicalDevice()
    {
        int bestScore = 0;

        for (VkPhysicalDevice candidate : EnumerateVulkan<VkPhysicalDevice>(vkEnumeratePhysicalDevices, instance))
        {
            VkPhysicalDeviceProperties candidateProperties;
            vkGetPhysicalDeviceProperties(candidate, &candidateProperties);

            QUEST_INFO(LogVulkan, "Checking device: {}", candidateProperties.deviceName);

            const std::optional<uint32_t> queueFamily = FindGraphicsQueueFamily(instance, candidate);
            if (candidateProperties.apiVersion < VulkanAPIVersion || !queueFamily || !HasDeviceExtensions(candidate))
            {
                QUEST_INFO(LogVulkan, "Skipping {}, it lacks something important", candidateProperties.deviceName);
                continue;
            }

            const int score = ScoreDeviceType(candidateProperties.deviceType);
            if (score > bestScore)
            {
                bestScore = score;
                physicalDevice = candidate;
                deviceProperties = candidateProperties;
                graphicsQueueFamily = *queueFamily;
            }
        }

        if (!physicalDevice)
        {
            QUEST_ERROR(LogVulkan, "No GPU supports Vulkan {}.{} and presenting to a window",
                VK_API_VERSION_MAJOR(VulkanAPIVersion),
                VK_API_VERSION_MINOR(VulkanAPIVersion));
            return false;
        }

        QUEST_INFO(LogVulkan, "Using {} (Vulkan {}.{}.{})", deviceProperties.deviceName,
           VK_API_VERSION_MAJOR(deviceProperties.apiVersion), VK_API_VERSION_MINOR(deviceProperties.apiVersion),
           VK_API_VERSION_PATCH(deviceProperties.apiVersion));

        return true;
    }

    bool VulkanContext::CreateDevice()
    {
        const float priority = 1.0f;

        const VkDeviceQueueCreateInfo queueInfo {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = graphicsQueueFamily,
            .queueCount = 1,
            .pQueuePriorities = &priority,
        };

        VkPhysicalDeviceVulkan11Features features11 {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
            .shaderDrawParameters = VK_TRUE, // For SV_VertexID in Slang
        };

        VkPhysicalDeviceVulkan12Features features12 {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
            .pNext = &features11,
            .scalarBlockLayout = VK_TRUE,
            .timelineSemaphore = VK_TRUE,
            .bufferDeviceAddress = VK_TRUE,
        };
        VkPhysicalDeviceVulkan13Features features13 {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
            .pNext = &features12,
            .synchronization2 = VK_TRUE,
            .dynamicRendering = VK_TRUE,
        };

        VkPhysicalDeviceVulkan14Features features14 {
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
            .pNext = &features13,
            .pushDescriptor = VK_TRUE
        };

        const VkDeviceCreateInfo deviceInfo {
            .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
            .pNext = &features14,
            .queueCreateInfoCount = 1,
            .pQueueCreateInfos = &queueInfo,
            .enabledExtensionCount = static_cast<uint32_t>(std::size(DeviceExtensions)),
            .ppEnabledExtensionNames = DeviceExtensions,
        };
        if (!QUEST_VK_CHECK(vkCreateDevice(physicalDevice, &deviceInfo, nullptr, &device)))
            return false;

        // Load all functions that use the device
        volkLoadDevice(device);

        vkGetDeviceQueue(device, graphicsQueueFamily, 0, &graphicsQueue);

        return true;
    }

    bool VulkanContext::CreateAllocator()
    {
        VmaAllocatorCreateInfo allocatorInfo {
            .physicalDevice = physicalDevice,
            .device = device,
            .instance = instance,
            .vulkanApiVersion = VulkanAPIVersion
        };

        VmaVulkanFunctions functions;
        if (!QUEST_VK_CHECK(vmaImportVulkanFunctionsFromVolk(&allocatorInfo, &functions)))
            return false;
        allocatorInfo.pVulkanFunctions = &functions;

        return QUEST_VK_CHECK(vmaCreateAllocator(&allocatorInfo, &allocator));
    }

    void VulkanContext::SetObjectName(VkObjectType type, uint64_t handle, const std::string& name) const
    {
        // The function is null when the debug utils extension is off, as in Shipping
        if (!vkSetDebugUtilsObjectNameEXT || name.empty())
            return;

        const VkDebugUtilsObjectNameInfoEXT nameInfo {
            .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
            .objectType = type,
            .objectHandle = handle,
            .pObjectName = name.c_str(),
        };
        QUEST_VK_CHECK(vkSetDebugUtilsObjectNameEXT(device, &nameInfo));
    }
}
