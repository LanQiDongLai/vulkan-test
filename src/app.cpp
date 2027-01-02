#include "app.h"

App::App(int window_width, int window_height, GetSurfaceKHRFunc getSurfaceFunc) {
  window_width_ = window_width;
  window_height_ = window_height;
  getSurfaceFunc_ = getSurfaceFunc;
}

App::~App() {
}

void App::init() {
  createInstance();
  pickPhyDevice();
  pickQueueFamily();
  createDevice();
  auto surfaceKHR = getSurfaceFunc_(instance_);
}

void App::createInstance() {
  std::vector layers = vk::enumerateInstanceLayerProperties();
  std::vector extensions = vk::enumerateInstanceExtensionProperties();
  std::printf("layers:\n");
  for(auto& layer: layers) {
    std::printf("\t%s\n", layer.layerName.data());
  }
  std::printf("extensions:\n");
  for(auto& extension: extensions) {
    std::printf("\t%s\n", extension.extensionName.data());
  }

  std::vector<const char*> enabled_extension_names;
  for(auto& extension: extensions) {
    if(!std::strcmp(extension.extensionName,VK_KHR_SURFACE_EXTENSION_NAME)) {
      enabled_extension_names.push_back(extension.extensionName);
    }
  }
  std::vector<const char *> enabled_layer_names;
  for(auto& layer: layers) {
    if(!std::strcmp(layer.layerName, "VK_LAYER_KHRONOS_validation")) {
      enabled_layer_names.push_back(layer.layerName);
    }
  }

  vk::ApplicationInfo application_info;
  application_info.setApplicationVersion(VK_VERSION_1_0)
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
  for(auto& device: devices) {
    if(device.getProperties().deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
      physical_device_ = device;
    }
  }
  std::printf("physical_device: %s\n", physical_device_.getProperties().deviceName.data());
}

void App::pickQueueFamily() {
  auto queue_family_properties = physical_device_.getQueueFamilyProperties();
  for(int i = 0; i < queue_family_properties.size(); i++) {
    auto& property = queue_family_properties[i];
    if(property.queueFlags & vk::QueueFlags::BitsType::eGraphics) {
      graphic_family_index_ = i;
    }
    if(property.queueFlags & vk::QueueFlags::BitsType::eTransfer) {
      present_family_index_ = i;
    }
  }
}

void App::createDevice() {
  vk::DeviceCreateInfo create_info;
  std::vector<const char *> extension_names;
  std::vector<vk::DeviceQueueCreateInfo> queue_create_infos;
  if (graphic_family_index_ == present_family_index_) {
    vk::DeviceQueueCreateInfo queue_create_info;
    float queue_priority = 1;
    queue_create_info.setQueuePriorities(queue_priority)
                     .setQueueFamilyIndex(graphic_family_index_)
                     .setQueueCount(1);
  }
  else {
    vk::DeviceQueueCreateInfo queue_create_info;
    float graphic_queue_priority = 1;
    queue_create_info.setQueuePriorities(graphic_queue_priority)
                     .setQueueFamilyIndex(graphic_family_index_)
                     .setQueueCount(1);
    queue_create_infos.push_back(queue_create_info);
    float present_queue_priority = 1;
    queue_create_info.setQueuePriorities(present_queue_priority)
                     .setQueueFamilyIndex(present_family_index_)
                     .setQueueCount(1);
    queue_create_infos.push_back(queue_create_info);
  }

  extension_names.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
  create_info.setPEnabledExtensionNames(extension_names)
             .setQueueCreateInfos(queue_create_infos);
  device_ = physical_device_.createDevice(create_info);
}