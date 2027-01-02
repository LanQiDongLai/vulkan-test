#include "app.h"
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan_core.h>

App::App() {
  createInstance();
  pickPhyDevice();
}

App::~App() {
}

void App::createInstance() {
  std::vector layers = vk::enumerateInstanceLayerProperties();
  std::vector extensions = vk::enumerateInstanceExtensionProperties();
  std::printf("layers:\n");
  for(auto layer: layers) {
    std::printf("\t%s\n", layer.layerName.data());
  }
  std::printf("extensions:\n");
  for(auto extension: extensions) {
    std::printf("\t%s\n", extension.extensionName.data());
  }

  std::vector<const char*> enabled_extension_names;
  for(auto extension: extensions) {
    if(!std::strcmp(extension.extensionName,VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
      enabled_extension_names.push_back(extension.extensionName);
    }
    if(!std::strcmp(extension.extensionName,VK_KHR_SURFACE_EXTENSION_NAME)) {
      enabled_extension_names.push_back(extension.extensionName);
    }
  }

  std::vector<const char *> enabled_layer_names;
  for(auto layer: layers) {
    if(!std::strcmp(layer.layerName, "VK_LAYER_KHRONOS_validation")) {
      enabled_layer_names.push_back(layer.layerName);
    }
  }

  vk::ApplicationInfo application_info;
  application_info.setApplicationVersion(VK_VERSION_1_4)
                  .setPApplicationName("vulkan-test")
                  .setApiVersion(VK_API_VERSION_1_1)
                  .setEngineVersion(VK_VERSION_1_0)
                  .setPEngineName("none");
  vk::InstanceCreateInfo create_info;
  create_info.setPApplicationInfo(&application_info)
             .setPEnabledExtensionNames(enabled_extension_names)
             .setPEnabledLayerNames(enabled_layer_names);
  instance_ = vk::createInstance(create_info, nullptr);
}

void App::pickPhyDevice() {
  std::vector<vk::PhysicalDevice> devices = instance_.enumeratePhysicalDevices();
  for(auto device: devices) {
    if(device.getProperties().deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
      physical_device_ = device;
    }
  }
  std::printf("physical_device: %s\n", physical_device_.getProperties().deviceName.data());
}

void App::createDevice() {
  vk::DeviceCreateInfo create_info;
  std::vector<const char *> extension_names;
  std::vector<vk::DeviceQueueCreateInfo> queue_create_info;
  create_info.setPEnabledExtensionNames(extension_names)
             .setQueueCreateInfos(queue_create_info);
  device_ = physical_device_.createDevice(create_info);
}