#pragma once
#include "vulkan/vulkan.hpp"
#include <functional>
#include <vulkan/vulkan.hpp>

using GetSurfaceKHRFunc = std::function< vk::SurfaceKHR (vk::Instance)>;

class App {
public:
  App(int window_width, int window_height, GetSurfaceKHRFunc getSurfaceFunc);
  void init();
  ~App();
private:
  void pickPhyDevice();
  void createInstance();
  void pickQueueFamily();
  void createDevice();
  vk::Instance instance_;
  vk::PhysicalDevice physical_device_;
  vk::Device device_;
  int graphic_family_index_ = 0;
  int present_family_index_ = 0;
  int window_width_ = 0;
  int window_height_ = 0;
  GetSurfaceKHRFunc getSurfaceFunc_;
};