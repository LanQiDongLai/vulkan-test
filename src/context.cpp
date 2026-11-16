// Vulkan 上下文: Instance / Surface / 物理设备 / 逻辑设备

#include "app.h"

#include <iostream>
#include <string>
#include <vector>

namespace vkapp {
namespace {

bool hasValidationLayer() {
  uint32_t count = 0;
  vkEnumerateInstanceLayerProperties(&count, nullptr);
  std::vector<VkLayerProperties> layers(count);
  vkEnumerateInstanceLayerProperties(&count, layers.data());
  for (const auto &layer : layers) {
    if (std::string(layer.layerName) == "VK_LAYER_KHRONOS_validation") {
      return true;
    }
  }
  return false;
}

}  // namespace

void createInstance(App &app) {
  // SDL 会告诉我们当前视频后端 (X11/Wayland) 需要哪些 instance 扩展
  uint32_t extensionCount = 0;
  SDL_Vulkan_GetInstanceExtensions(app.window, &extensionCount, nullptr);
  std::vector<const char *> extensions(extensionCount);
  SDL_Vulkan_GetInstanceExtensions(app.window, &extensionCount, extensions.data());

  std::vector<const char *> layers;
  if (hasValidationLayer()) {
    layers.push_back("VK_LAYER_KHRONOS_validation");
  } else {
    std::cout << "[提示] 未安装 VK_LAYER_KHRONOS_validation，跳过校验层\n";
  }

  VkApplicationInfo appInfo{};
  appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  appInfo.pApplicationName = "vulkan-triangle";
  appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.pEngineName = "none";
  appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion = VK_API_VERSION_1_1;

  VkInstanceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  createInfo.pApplicationInfo = &appInfo;
  createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  createInfo.ppEnabledExtensionNames = extensions.data();
  createInfo.enabledLayerCount = static_cast<uint32_t>(layers.size());
  createInfo.ppEnabledLayerNames = layers.empty() ? nullptr : layers.data();

  VK_CHECK(vkCreateInstance(&createInfo, nullptr, &app.instance));
}

void createSurface(App &app) {
  if (!SDL_Vulkan_CreateSurface(app.window, app.instance, &app.surface)) {
    throw std::runtime_error(std::string("创建 Vulkan Surface 失败: ") +
                             SDL_GetError());
  }
}

void pickPhysicalDevice(App &app) {
  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(app.instance, &deviceCount, nullptr);
  if (deviceCount == 0) {
    throw std::runtime_error("没有找到支持 Vulkan 的显卡");
  }
  std::vector<VkPhysicalDevice> devices(deviceCount);
  vkEnumeratePhysicalDevices(app.instance, &deviceCount, devices.data());

  int bestScore = -1;
  for (VkPhysicalDevice device : devices) {
    // 找图形队列，以及能向当前 surface 呈现的队列
    uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, nullptr);
    std::vector<VkQueueFamilyProperties> families(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &familyCount, families.data());

    uint32_t graphics = UINT32_MAX;
    uint32_t present = UINT32_MAX;
    for (uint32_t i = 0; i < familyCount; ++i) {
      if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
          graphics == UINT32_MAX) {
        graphics = i;
      }
      VkBool32 presentSupport = VK_FALSE;
      vkGetPhysicalDeviceSurfaceSupportKHR(device, i, app.surface, &presentSupport);
      if (presentSupport && present == UINT32_MAX) {
        present = i;
      }
    }
    if (graphics == UINT32_MAX || present == UINT32_MAX) {
      continue;
    }

    // 必须支持 swapchain 扩展
    uint32_t extCount = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, nullptr);
    std::vector<VkExtensionProperties> exts(extCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extCount, exts.data());
    bool hasSwapchain = false;
    for (const auto &ext : exts) {
      if (std::string(ext.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME) {
        hasSwapchain = true;
      }
    }
    if (!hasSwapchain) {
      continue;
    }

    // surface 必须至少有可用的格式和呈现模式
    uint32_t formatCount = 0;
    uint32_t modeCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, app.surface, &formatCount, nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, app.surface, &modeCount,
                                              nullptr);
    if (formatCount == 0 || modeCount == 0) {
      continue;
    }

    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(device, &props);

    // 独立显卡优先
    int score = (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 1000 : 100;
    score += static_cast<int>(props.limits.maxImageDimension2D / 1024);

    if (score > bestScore) {
      bestScore = score;
      app.physicalDevice = device;
      app.graphicsFamily = graphics;
      app.presentFamily = present;
      std::cout << "使用显卡: " << props.deviceName << "\n";
    }
  }

  if (app.physicalDevice == VK_NULL_HANDLE) {
    throw std::runtime_error("没有找到满足要求的显卡");
  }
}

void createLogicalDevice(App &app) {
  // 图形队列和呈现队列可能属于不同的 queue family
  std::vector<uint32_t> uniqueFamilies = {app.graphicsFamily};
  if (app.presentFamily != app.graphicsFamily) {
    uniqueFamilies.push_back(app.presentFamily);
  }

  const float priority = 1.0f;
  std::vector<VkDeviceQueueCreateInfo> queueInfos;
  for (uint32_t family : uniqueFamilies) {
    VkDeviceQueueCreateInfo queueInfo{};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = family;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;
    queueInfos.push_back(queueInfo);
  }

  const char *deviceExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  VkPhysicalDeviceFeatures features{};

  VkDeviceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
  createInfo.pQueueCreateInfos = queueInfos.data();
  createInfo.pEnabledFeatures = &features;
  createInfo.enabledExtensionCount = 1;
  createInfo.ppEnabledExtensionNames = deviceExtensions;

  VK_CHECK(vkCreateDevice(app.physicalDevice, &createInfo, nullptr, &app.device));

  vkGetDeviceQueue(app.device, app.graphicsFamily, 0, &app.graphicsQueue);
  vkGetDeviceQueue(app.device, app.presentFamily, 0, &app.presentQueue);
}

}  // namespace vkapp
