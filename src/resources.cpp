// 命令池/命令缓冲、同步对象与顶点缓冲

#include "app.h"

#include <cstring>

namespace vkapp {
namespace {

void createBuffer(App &app, VkDeviceSize size, VkBufferUsageFlags usage,
                  VkMemoryPropertyFlags properties, VkBuffer &buffer,
                  VkDeviceMemory &memory) {
  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = size;
  bufferInfo.usage = usage;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  VK_CHECK(vkCreateBuffer(app.device, &bufferInfo, nullptr, &buffer));

  VkMemoryRequirements requirements{};
  vkGetBufferMemoryRequirements(app.device, buffer, &requirements);

  VkMemoryAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = requirements.size;
  allocInfo.memoryTypeIndex =
      findMemoryType(app, requirements.memoryTypeBits, properties);
  VK_CHECK(vkAllocateMemory(app.device, &allocInfo, nullptr, &memory));
  VK_CHECK(vkBindBufferMemory(app.device, buffer, memory, 0));
}

// 用一次性命令缓冲把数据从 src 拷到 dst (上传完就同步等待)
void copyBuffer(App &app, VkBuffer src, VkBuffer dst, VkDeviceSize size) {
  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = app.commandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = 1;

  VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
  VK_CHECK(vkAllocateCommandBuffers(app.device, &allocInfo, &commandBuffer));

  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VK_CHECK(vkBeginCommandBuffer(commandBuffer, &beginInfo));

  VkBufferCopy copyRegion{};
  copyRegion.srcOffset = 0;
  copyRegion.dstOffset = 0;
  copyRegion.size = size;
  vkCmdCopyBuffer(commandBuffer, src, dst, 1, &copyRegion);

  VK_CHECK(vkEndCommandBuffer(commandBuffer));

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffer;
  VK_CHECK(vkQueueSubmit(app.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE));
  VK_CHECK(vkQueueWaitIdle(app.graphicsQueue));

  vkFreeCommandBuffers(app.device, app.commandPool, 1, &commandBuffer);
}

}  // namespace

uint32_t findMemoryType(App &app, uint32_t typeFilter,
                        VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties memoryProperties{};
  vkGetPhysicalDeviceMemoryProperties(app.physicalDevice, &memoryProperties);

  for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i) {
    const bool typeMatches = (typeFilter & (1u << i)) != 0;
    const bool propertiesMatch =
        (memoryProperties.memoryTypes[i].propertyFlags & properties) == properties;
    if (typeMatches && propertiesMatch) {
      return i;
    }
  }
  throw std::runtime_error("找不到满足要求的内存类型");
}

void createCommandBuffers(App &app) {
  VkCommandPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolInfo.queueFamilyIndex = app.graphicsFamily;
  VK_CHECK(vkCreateCommandPool(app.device, &poolInfo, nullptr, &app.commandPool));

  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = app.commandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = kMaxFramesInFlight;
  VK_CHECK(vkAllocateCommandBuffers(app.device, &allocInfo, app.commandBuffers.data()));
}

void createSyncObjects(App &app) {
  VkSemaphoreCreateInfo semaphoreInfo{};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  VkFenceCreateInfo fenceInfo{};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;  // 第一帧无需等待

  for (uint32_t i = 0; i < kMaxFramesInFlight; ++i) {
    VK_CHECK(vkCreateSemaphore(app.device, &semaphoreInfo, nullptr,
                               &app.imageAvailable[i]));
    VK_CHECK(vkCreateFence(app.device, &fenceInfo, nullptr, &app.inFlightFences[i]));
  }
}

// 每个 swapchain image 一个"渲染完成"信号量，跟随 swapchain 一起重建
void createRenderFinishedSemaphores(App &app) {
  VkSemaphoreCreateInfo semaphoreInfo{};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  app.renderFinished.assign(app.swapchainImages.size(), VK_NULL_HANDLE);
  for (VkSemaphore &semaphore : app.renderFinished) {
    VK_CHECK(vkCreateSemaphore(app.device, &semaphoreInfo, nullptr, &semaphore));
  }
}

// 把 kVertices 上传到设备本地的顶点缓冲
void createVertexBuffer(App &app) {
  const VkDeviceSize bufferSize = sizeof(Vertex) * kVertices.size();

  // 1) 先在 CPU 可见的暂存缓冲里填数据
  VkBuffer stagingBuffer = VK_NULL_HANDLE;
  VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
  createBuffer(app, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
               VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                   VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
               stagingBuffer, stagingMemory);

  void *mapped = nullptr;
  VK_CHECK(vkMapMemory(app.device, stagingMemory, 0, bufferSize, 0, &mapped));
  std::memcpy(mapped, kVertices.data(), static_cast<size_t>(bufferSize));
  vkUnmapMemory(app.device, stagingMemory);

  // 2) 真正的顶点缓冲放设备本地内存，GPU 读取最快
  createBuffer(app, bufferSize,
               VK_BUFFER_USAGE_TRANSFER_DST_BIT |
                   VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
               VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, app.vertexBuffer,
               app.vertexBufferMemory);

  // 3) 拷贝过去，然后释放暂存缓冲
  copyBuffer(app, stagingBuffer, app.vertexBuffer, bufferSize);

  vkDestroyBuffer(app.device, stagingBuffer, nullptr);
  vkFreeMemory(app.device, stagingMemory, nullptr);
}

}  // namespace vkapp
