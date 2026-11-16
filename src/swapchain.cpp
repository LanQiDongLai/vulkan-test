// 交换链、图像视图、帧缓冲与 MSAA 图像 (尺寸依赖窗口大小)

#include "app.h"

#include <algorithm>
#include <iostream>
#include <vector>

namespace vkapp {
namespace {

VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &formats) {
  // 优先 SRGB，颜色显示才正确
  for (const auto &format : formats) {
    if (format.format == VK_FORMAT_B8G8R8A8_SRGB &&
        format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      return format;
    }
  }
  return formats[0];
}

VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR> &modes) {
  // MAILBOX 延迟更低，没有就退回 FIFO(垂直同步)
  for (VkPresentModeKHR mode : modes) {
    if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
      return mode;
    }
  }
  return VK_PRESENT_MODE_FIFO_KHR;
}

VkCompositeAlphaFlagBitsKHR chooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported) {
  const VkCompositeAlphaFlagBitsKHR candidates[] = {
      VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
      VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR};
  for (VkCompositeAlphaFlagBitsKHR flag : candidates) {
    if (supported & flag) {
      return flag;
    }
  }
  return VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
}

}  // namespace

void createSwapchain(App &app) {
  VkSurfaceCapabilitiesKHR caps{};
  VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(app.physicalDevice, app.surface,
                                                     &caps));

  uint32_t formatCount = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(app.physicalDevice, app.surface, &formatCount,
                                       nullptr);
  std::vector<VkSurfaceFormatKHR> formats(formatCount);
  vkGetPhysicalDeviceSurfaceFormatsKHR(app.physicalDevice, app.surface, &formatCount,
                                       formats.data());

  uint32_t modeCount = 0;
  vkGetPhysicalDeviceSurfacePresentModesKHR(app.physicalDevice, app.surface, &modeCount,
                                            nullptr);
  std::vector<VkPresentModeKHR> modes(modeCount);
  vkGetPhysicalDeviceSurfacePresentModesKHR(app.physicalDevice, app.surface, &modeCount,
                                            modes.data());

  const VkSurfaceFormatKHR surfaceFormat = chooseSurfaceFormat(formats);
  const VkPresentModeKHR presentMode = choosePresentMode(modes);

  VkExtent2D extent = caps.currentExtent;
  if (extent.width == UINT32_MAX) {
    // currentExtent 为 UINT32_MAX 表示大小由我们自己决定
    int drawableWidth = 0;
    int drawableHeight = 0;
    SDL_Vulkan_GetDrawableSize(app.window, &drawableWidth, &drawableHeight);
    extent.width = std::clamp(static_cast<uint32_t>(drawableWidth),
                              caps.minImageExtent.width, caps.maxImageExtent.width);
    extent.height = std::clamp(static_cast<uint32_t>(drawableHeight),
                               caps.minImageExtent.height, caps.maxImageExtent.height);
  }

  uint32_t imageCount = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
    imageCount = caps.maxImageCount;
  }

  VkSwapchainCreateInfoKHR createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  createInfo.surface = app.surface;
  createInfo.minImageCount = imageCount;
  createInfo.imageFormat = surfaceFormat.format;
  createInfo.imageColorSpace = surfaceFormat.colorSpace;
  createInfo.imageExtent = extent;
  createInfo.imageArrayLayers = 1;
  createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

  const uint32_t familyIndices[] = {app.graphicsFamily, app.presentFamily};
  if (app.graphicsFamily != app.presentFamily) {
    createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    createInfo.queueFamilyIndexCount = 2;
    createInfo.pQueueFamilyIndices = familyIndices;
  } else {
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  }

  createInfo.preTransform = caps.currentTransform;
  createInfo.compositeAlpha = chooseCompositeAlpha(caps.supportedCompositeAlpha);
  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE;
  createInfo.oldSwapchain = VK_NULL_HANDLE;

  VK_CHECK(vkCreateSwapchainKHR(app.device, &createInfo, nullptr, &app.swapchain));

  uint32_t actualCount = 0;
  vkGetSwapchainImagesKHR(app.device, app.swapchain, &actualCount, nullptr);
  app.swapchainImages.resize(actualCount);
  vkGetSwapchainImagesKHR(app.device, app.swapchain, &actualCount,
                          app.swapchainImages.data());

  app.swapchainFormat = surfaceFormat.format;
  app.swapchainExtent = extent;
}

void createImageViews(App &app) {
  app.swapchainImageViews.resize(app.swapchainImages.size());
  for (size_t i = 0; i < app.swapchainImages.size(); ++i) {
    VkImageViewCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    createInfo.image = app.swapchainImages[i];
    createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    createInfo.format = app.swapchainFormat;
    createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    createInfo.subresourceRange.baseMipLevel = 0;
    createInfo.subresourceRange.levelCount = 1;
    createInfo.subresourceRange.baseArrayLayer = 0;
    createInfo.subresourceRange.layerCount = 1;

    VK_CHECK(vkCreateImageView(app.device, &createInfo, nullptr,
                               &app.swapchainImageViews[i]));
  }
}

void createFramebuffers(App &app) {
  app.framebuffers.resize(app.swapchainImageViews.size());
  for (size_t i = 0; i < app.swapchainImageViews.size(); ++i) {
    // 顺序必须和 render pass 里的附件索引一致: 0 = MSAA, 1 = resolve 目标
    const VkImageView attachments[] = {app.msaaImageView,
                                       app.swapchainImageViews[i]};

    VkFramebufferCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    createInfo.renderPass = app.renderPass;
    createInfo.attachmentCount = 2;
    createInfo.pAttachments = attachments;
    createInfo.width = app.swapchainExtent.width;
    createInfo.height = app.swapchainExtent.height;
    createInfo.layers = 1;

    VK_CHECK(vkCreateFramebuffer(app.device, &createInfo, nullptr,
                                 &app.framebuffers[i]));
  }
}

// 挑一个可用采样数。目标 4x，不支持就逐级降。
// 需要同时满足: 设备队列的 framebufferColorSampleCounts 和该格式的 sampleCounts
VkSampleCountFlagBits chooseSampleCount(App &app) {
  VkPhysicalDeviceProperties props{};
  vkGetPhysicalDeviceProperties(app.physicalDevice, &props);

  VkImageFormatProperties formatProps{};
  const VkResult result = vkGetPhysicalDeviceImageFormatProperties(
      app.physicalDevice, app.swapchainFormat, VK_IMAGE_TYPE_2D,
      VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, 0,
      &formatProps);

  VkSampleCountFlags counts = props.limits.framebufferColorSampleCounts;
  if (result == VK_SUCCESS) {
    counts &= formatProps.sampleCounts;
  }

  if (counts & VK_SAMPLE_COUNT_8_BIT) {
    std::cout << "MSAA: 8x\n";
    return VK_SAMPLE_COUNT_8_BIT;
  }
  if (counts & VK_SAMPLE_COUNT_4_BIT) {
    std::cout << "MSAA: 4x\n";
    return VK_SAMPLE_COUNT_4_BIT;
  }
  if (counts & VK_SAMPLE_COUNT_2_BIT) {
    std::cout << "MSAA: 2x (不支持 4x)\n";
    return VK_SAMPLE_COUNT_2_BIT;
  }
  std::cout << "MSAA: 不可用，回退到 1x\n";
  return VK_SAMPLE_COUNT_1_BIT;
}

// 创建多重采样颜色图像 (只当渲染目标用，不需要 CPU 访问)
void createMsaaImage(App &app) {
  VkImageCreateInfo imageInfo{};
  imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  imageInfo.imageType = VK_IMAGE_TYPE_2D;
  imageInfo.extent.width = app.swapchainExtent.width;
  imageInfo.extent.height = app.swapchainExtent.height;
  imageInfo.extent.depth = 1;
  imageInfo.mipLevels = 1;
  imageInfo.arrayLayers = 1;
  imageInfo.format = app.swapchainFormat;  // 必须和交换链格式一致，resolve 才能做
  imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
  imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  imageInfo.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  imageInfo.samples = app.msaaSamples;  // 关键: 采样数
  imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  VK_CHECK(vkCreateImage(app.device, &imageInfo, nullptr, &app.msaaImage));

  // 图像也要显式分配并绑定显存 (和 buffer 一样的两步)
  VkMemoryRequirements requirements{};
  vkGetImageMemoryRequirements(app.device, app.msaaImage, &requirements);

  VkMemoryAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = requirements.size;
  allocInfo.memoryTypeIndex = findMemoryType(
      app, requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VK_CHECK(vkAllocateMemory(app.device, &allocInfo, nullptr, &app.msaaImageMemory));
  VK_CHECK(vkBindImageMemory(app.device, app.msaaImage, app.msaaImageMemory, 0));

  VkImageViewCreateInfo viewInfo{};
  viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  viewInfo.image = app.msaaImage;
  viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
  viewInfo.format = app.swapchainFormat;
  viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  viewInfo.subresourceRange.baseMipLevel = 0;
  viewInfo.subresourceRange.levelCount = 1;
  viewInfo.subresourceRange.baseArrayLayer = 0;
  viewInfo.subresourceRange.layerCount = 1;
  VK_CHECK(vkCreateImageView(app.device, &viewInfo, nullptr, &app.msaaImageView));
}

void destroyMsaaImage(App &app) {
  if (app.msaaImageView != VK_NULL_HANDLE) {
    vkDestroyImageView(app.device, app.msaaImageView, nullptr);
    app.msaaImageView = VK_NULL_HANDLE;
  }
  if (app.msaaImage != VK_NULL_HANDLE) {
    vkDestroyImage(app.device, app.msaaImage, nullptr);
    app.msaaImage = VK_NULL_HANDLE;
  }
  if (app.msaaImageMemory != VK_NULL_HANDLE) {
    vkFreeMemory(app.device, app.msaaImageMemory, nullptr);
    app.msaaImageMemory = VK_NULL_HANDLE;
  }
}

void cleanupSwapchain(App &app) {
  for (VkFramebuffer framebuffer : app.framebuffers) {
    vkDestroyFramebuffer(app.device, framebuffer, nullptr);
  }
  app.framebuffers.clear();

  // MSAA 图像尺寸跟着交换链走，所以也在这里销毁
  destroyMsaaImage(app);

  for (VkImageView view : app.swapchainImageViews) {
    vkDestroyImageView(app.device, view, nullptr);
  }
  app.swapchainImageViews.clear();

  for (VkSemaphore semaphore : app.renderFinished) {
    vkDestroySemaphore(app.device, semaphore, nullptr);
  }
  app.renderFinished.clear();

  if (app.swapchain != VK_NULL_HANDLE) {
    vkDestroySwapchainKHR(app.device, app.swapchain, nullptr);
    app.swapchain = VK_NULL_HANDLE;
  }
}

void recreateSwapchain(App &app) {
  // 窗口最小化时绘制区大小为 0，先等它恢复
  int width = 0;
  int height = 0;
  SDL_Vulkan_GetDrawableSize(app.window, &width, &height);
  while ((width == 0 || height == 0) && !app.quitRequested) {
    SDL_Event event;
    SDL_WaitEvent(&event);
    if (event.type == SDL_QUIT) {
      app.quitRequested = true;
      return;
    }
    SDL_Vulkan_GetDrawableSize(app.window, &width, &height);
  }

  vkDeviceWaitIdle(app.device);

  cleanupSwapchain(app);
  createSwapchain(app);
  createMsaaImage(app);  // 尺寸变了，MSAA 图像要按新尺寸重建
  createRenderFinishedSemaphores(app);
  createImageViews(app);
  createFramebuffers(app);
}

}  // namespace vkapp
