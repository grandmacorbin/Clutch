#include "ctpch.h"
#include "VulkanContext.h"



namespace Clutch {
	bool enableValidationLayers = true;
	const std::vector<char const*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};
	std::vector<const char*> requiredDeviceExtensions = { 
		VK_KHR_SWAPCHAIN_EXTENSION_NAME,
		VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME,
		VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
		VK_KHR_RAY_QUERY_EXTENSION_NAME,
		VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
	};

	void VulkanContext::init()
	{
		// Initialize Vulkan instance, physical device, logical device, swapchain, etc.
		createInstance();
		pickPhysicalDevice();
		createDevice();
	}

	void VulkanContext::destroy()
	{
		if (m_Device != VK_NULL_HANDLE)
		{
			vkDestroyDevice(m_Device, nullptr);
			m_Device = VK_NULL_HANDLE;
		}
		if (m_Instance != VK_NULL_HANDLE)
		{
			vkDestroyInstance(m_Instance, nullptr);
			m_Instance = VK_NULL_HANDLE;
		}
	}

	static bool s_GLFWInitialized = false;
	static void GLFWErrorCallback(int error, const char* description)
	{
		CT_CORE_ERROR("GLFW Error ({0}): {1}", error, description);
	}

	void VulkanContext::createInstance()
	{
		

		if (!s_GLFWInitialized)
		{
			int success = glfwInit();
			CT_CORE_ASSERT(success, "Could not initialize GLFW!");
			glfwSetErrorCallback(GLFWErrorCallback);
			s_GLFWInitialized = true;
		}

		if (volkInitialize() != VK_SUCCESS)
		{
			CT_CORE_ERROR("Failed to initialize volk!");
			return;
		}

		VkApplicationInfo appInfo{
			.pApplicationName = "Clutch Application",
			.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
			.pEngineName = "Clutch Engine",
			.engineVersion = VK_MAKE_VERSION(1, 0, 0),
			.apiVersion = VK_API_VERSION_1_4
		};
		m_ApiVersion = appInfo.apiVersion;

		std::vector<char const*> requiredLayers;
		if (enableValidationLayers)
		{
			requiredLayers.assign(validationLayers.begin(), validationLayers.end());
		}

		uint32_t layerCount = 0;
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

		std::vector<VkLayerProperties> layerProperties(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, layerProperties.data());

		for (const char* requiredLayer : requiredLayers)
		{
			bool found = std::ranges::any_of(layerProperties,
				[requiredLayer](const VkLayerProperties& layerProperty)
				{ return strcmp(layerProperty.layerName, requiredLayer) == 0; });

			if (!found)
			{
				CT_CORE_ERROR("Required layer not supported: {0}", requiredLayer);
				return;
			}
		}

		uint32_t supportedExtensionCount = 0;
		vkEnumerateInstanceExtensionProperties(nullptr, &supportedExtensionCount, nullptr);

		std::vector<VkExtensionProperties> extensionProperties(supportedExtensionCount);
		vkEnumerateInstanceExtensionProperties(nullptr, &supportedExtensionCount, extensionProperties.data());

		uint32_t glfwExtensionCount = 0;
		const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		std::vector extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
		if (enableValidationLayers)
		{
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
		}


		for (auto extension: extensions)
		{

			bool found = std::ranges::any_of(extensionProperties,
				[extension](const VkExtensionProperties& extensionProperty)
				{ return strcmp(extensionProperty.extensionName, extension) == 0; });

			if (!found)
			{
				CT_CORE_ERROR("Failed to find required Extension");
				return;
			}
		}

		VkInstanceCreateInfo createInfo{
			.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
			.pApplicationInfo = &appInfo,
			.enabledLayerCount = (uint32_t)requiredLayers.size(),
			.ppEnabledLayerNames = requiredLayers.data(),
			.enabledExtensionCount = (uint32_t)extensions.size(),
			.ppEnabledExtensionNames = extensions.data(),
		};

		if (vkCreateInstance(&createInfo, nullptr, &m_Instance) != VK_SUCCESS) {
			CT_CORE_ERROR("Failed to create instance");
			return;
		}

		volkLoadInstance(m_Instance);
	}

	void VulkanContext::pickPhysicalDevice()
	{
		uint32_t deviceCount = 0;
		vkEnumeratePhysicalDevices(m_Instance, &deviceCount, nullptr);

		std::vector<VkPhysicalDevice> physicalDevices(deviceCount);
		vkEnumeratePhysicalDevices(m_Instance, &deviceCount, physicalDevices.data());

		auto devIter = std::ranges::find_if(physicalDevices,
			[this](VkPhysicalDevice physicalDevice) { return isDeviceSuitable(physicalDevice); });

		if (devIter == physicalDevices.end())
		{
			CT_CORE_ERROR("Failed to find a suitable GPU!");
			return;
		}

		m_PhysicalDevice = *devIter;
	}

	void VulkanContext::createDevice()
	{
		// Create logical device and retrieve graphics and present queues
		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queueFamilyCount, NULL);
		
		VkQueueFamilyProperties* queueFamilyProperties =
			(VkQueueFamilyProperties*)malloc(queueFamilyCount * sizeof(VkQueueFamilyProperties));
		vkGetPhysicalDeviceQueueFamilyProperties(m_PhysicalDevice, &queueFamilyCount, queueFamilyProperties);

		uint32_t graphisIndex = UINT32_MAX;
		for (uint32_t i = 0; i < queueFamilyCount; i++)
		{
			if (queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
				m_GraphicsIndex = i;
				break;
			}
		}

		float queuePriority = 1.0f;
		VkDeviceQueueCreateInfo deviceQueueCreateInfo = {
			.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
			.queueFamilyIndex = m_GraphicsIndex,
			.queueCount = 1,
			.pQueuePriorities = &queuePriority,
		};
		free(queueFamilyProperties);

		VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,
			.pNext = NULL,
			.accelerationStructure = VK_TRUE,
		};

		VkPhysicalDeviceRayQueryFeaturesKHR rayQueryFeatures = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR,
			.pNext = &accelerationStructureFeatures,
			.rayQuery = VK_TRUE,
		};

		VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicStateFeatures = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
			.pNext = &rayQueryFeatures,
			.extendedDynamicState = VK_TRUE,
		};

		VkPhysicalDeviceVulkan13Features vulkan13Features = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
			.pNext = &extendedDynamicStateFeatures,
			.synchronization2 = VK_TRUE,
			.dynamicRendering = VK_TRUE,
		};

		VkPhysicalDeviceVulkan12Features vulkan12Features = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
			.pNext = &vulkan13Features,
			// Each pixel's reflection can hit a different object, so the texture array index varies per pixel
			.shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
			.bufferDeviceAddress = VK_TRUE,
		};

		VkPhysicalDeviceVulkan11Features vulkan11Features = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
			.pNext = &vulkan12Features,
			.shaderDrawParameters = VK_TRUE,
		};

		VkPhysicalDeviceFeatures2 features2 = {
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
			.pNext = &vulkan11Features,
			// Needed for 64-bit buffer addresses in shaders (reading vertex data of reflection hits)
			.features = {.shaderInt64 = VK_TRUE },
		};

		VkDeviceCreateInfo deviceCreateInfo{
			.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
			.pNext = &features2,
			.queueCreateInfoCount = 1,
			.pQueueCreateInfos = &deviceQueueCreateInfo,
			.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtensions.size()),
			.ppEnabledExtensionNames = requiredDeviceExtensions.data(),
		};

		VkResult result = vkCreateDevice(m_PhysicalDevice, &deviceCreateInfo, nullptr, &m_Device);
		if (result != VK_SUCCESS)
		{
			CT_CORE_ERROR("failed to create Device");
			return;
		}

		volkLoadDevice(m_Device);
		vkGetDeviceQueue(m_Device, m_GraphicsIndex, 0, &m_GraphicsQueue);
	}

	bool VulkanContext::isDeviceSuitable(VkPhysicalDevice const physicalDevice)
	{
		VkPhysicalDeviceProperties deviceProperties;
		vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);

		bool supportsVulkan1_3 = deviceProperties.apiVersion >= VK_API_VERSION_1_3;

		uint32_t QueueFamilyPropertiesCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &QueueFamilyPropertiesCount, nullptr);

		std::vector<VkQueueFamilyProperties> queueFamilies(QueueFamilyPropertiesCount);
		vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &QueueFamilyPropertiesCount, queueFamilies.data());
		bool supportsGraphics = std::ranges::any_of(queueFamilies, [](auto const& qfp) { return (qfp.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0; });

		uint32_t extensionCount = 0;
		vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);

		std::vector<VkExtensionProperties> availableDeviceExtensions(extensionCount);
		vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, availableDeviceExtensions.data());

		bool supportsAllRequiredExtensions = std::ranges::all_of(requiredDeviceExtensions,
			[&availableDeviceExtensions](const char* requiredExtension)
			{
				return std::ranges::any_of(availableDeviceExtensions,
					[requiredExtension](const VkExtensionProperties& availableExtension)
					{ return strcmp(availableExtension.extensionName, requiredExtension) == 0; });
			});

		if (!supportsAllRequiredExtensions)
		{
			// no error or warning just return false early so it doesnt have to check the features
			return false;
		}

		VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,
			.pNext = NULL,
		};
		VkPhysicalDeviceRayQueryFeaturesKHR rayQueryFeatures{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR,
			.pNext = &accelerationStructureFeatures
		};
		VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicStateFeatures{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
			.pNext = &rayQueryFeatures
		};
		VkPhysicalDeviceVulkan13Features vulkan13Features{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
			.pNext = &extendedDynamicStateFeatures
		};
		VkPhysicalDeviceVulkan12Features vulkan12Features{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
			.pNext = &vulkan13Features
		};
		VkPhysicalDeviceVulkan11Features vulkan11Features{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
			.pNext = &vulkan12Features
		};
		VkPhysicalDeviceFeatures2 features2{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
			.pNext = &vulkan11Features
		};

		vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);

		bool supportsRequiredFeatures = features2.features.shaderInt64 &&
			vulkan11Features.shaderDrawParameters &&
			vulkan12Features.bufferDeviceAddress &&
			vulkan12Features.shaderSampledImageArrayNonUniformIndexing &&
			vulkan13Features.dynamicRendering &&
			extendedDynamicStateFeatures.extendedDynamicState &&
			rayQueryFeatures.rayQuery &&
			accelerationStructureFeatures.accelerationStructure;

		// Return true if the physicalDevice meets all the criteria
		return supportsVulkan1_3 && supportsGraphics && supportsRequiredFeatures;
	}
}