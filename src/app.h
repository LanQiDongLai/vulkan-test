#pragma once
#include "vulkan/vulkan.hpp"
#include <vulkan/vulkan.hpp>

class App {
public:
  App();
  ~App();
private:
  void pickPhyDevice();
  void createInstance();
  void createDevice();
  vk::Instance instance_;
  vk::PhysicalDevice physical_device_;
  vk::Device device_;
};