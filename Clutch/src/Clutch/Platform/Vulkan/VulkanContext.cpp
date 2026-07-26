#include "ctpch.h"
#include "VulkanContext.h"



namespace Clutch {
	bool enableValidationLayers = true;
	const std::vector<char const*> validationLayers = {
		"VK_LAYER_KHRONOS_validation"
	};
	std::vector<const char*> requiredDeviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

	VulkanContext::VulkanContext(GLFWwindow* windowHandle)
		: m_WindowHandle(windowHandle)
	{
	}
	VulkanContext::~VulkanContext()
	{
	}

	void VulkanContext::init()
	{
		// Initialize Vulkan instance, physical device, logical device, swapchain, etc.
		createInstance();
		pickPhysicalDevice();
		createDevice();
		createSwapchain();
	}
	void VulkanContext::present()
	{
		// Present the rendered image to the swapchain
	}

	void VulkanContext::createInstance()
	{

		VkApplicationInfo appInfo{
			.pApplicationName = "Clutch Application",
			.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
			.pEngineName = "Clutch Engine",
			.engineVersion = VK_MAKE_VERSION(1, 0, 0),
			.apiVersion = VK_API_VERSION_1_4
		};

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
	}

	void VulkanContext::createSwapchain()
	{
		// Create swapchain and retrieve images and image views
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


		VkPhysicalDeviceExtendedDynamicStateFeaturesEXT extendedDynamicStateFeatures{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT
		};
		VkPhysicalDeviceVulkan13Features vulkan13Features{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
			.pNext = &extendedDynamicStateFeatures
		};
		VkPhysicalDeviceVulkan11Features vulkan11Features{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
			.pNext = &vulkan13Features
		};
		VkPhysicalDeviceFeatures2 features2{
			.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
			.pNext = &vulkan11Features
		};

		vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);

		bool supportsRequiredFeatures = vulkan11Features.shaderDrawParameters &&
			vulkan13Features.dynamicRendering &&
			extendedDynamicStateFeatures.extendedDynamicState;

		// Return true if the physicalDevice meets all the criteria
		return supportsVulkan1_3 && supportsGraphics && supportsAllRequiredExtensions && supportsRequiredFeatures;
	}
}