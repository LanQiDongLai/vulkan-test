// Vulkan + SDL2 绘制三角形的样例: 公共数据结构与各模块的接口声明
//
// 模块划分 (初始化顺序大致与下列顺序一致):
//   context.cpp   SDL 窗口之上的 Vulkan 上下文: Instance / Surface / 设备
//   swapchain.cpp 交换链、图像视图、帧缓冲、MSAA 图像，以及窗口变化时的重建
//   pipeline.cpp  渲染通道 (RenderPass) 与图形管线 (Pipeline)
//   resources.cpp 命令池/命令缓冲、同步对象、顶点缓冲
//   renderer.cpp  每帧的命令录制、提交与呈现
//   app.cpp       启动流程、事件处理、主循环、资源清理

#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

// 由 CMake 传入，指向编译好的 .spv 所在目录
#ifndef SHADER_DIR
#define SHADER_DIR "shaders"
#endif

namespace vkapp {

constexpr int kWidth = 1280;
constexpr int kHeight = 720;
// 同时可以有多少帧处于"飞行中"(已提交但未完成)，2 表示双缓冲
constexpr uint32_t kMaxFramesInFlight = 2;

// 出错就抛异常，避免到处写 if (result != VK_SUCCESS)
#define VK_CHECK(expr)                                                       \
  do {                                                                       \
    VkResult vkResult_ = (expr);                                             \
    if (vkResult_ != VK_SUCCESS) {                                           \
      throw std::runtime_error(std::string(#expr) + " 失败, VkResult = " +   \
                               std::to_string(static_cast<int>(vkResult_))); \
    }                                                                        \
  } while (false)

// ---------------------------------------------------------------------------
// 顶点数据: 由 CPU 端提供，再通过顶点缓冲上传给 GPU
// ---------------------------------------------------------------------------

struct Vertex {
  float pos[2];
  float color[3];

  // 顶点缓冲的绑定描述: 一个 vertex buffer, 每个顶点 sizeof(Vertex) 字节
  static VkVertexInputBindingDescription bindingDescription() {
    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    return binding;
  }

  // 属性描述: 告诉管线 Vertex 里哪几个 float 是位置、哪几个是颜色
  static std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions() {
    std::array<VkVertexInputAttributeDescription, 2> attributes{};
    // location 0 -> vec2 位置
    attributes[0].binding = 0;
    attributes[0].location = 0;
    attributes[0].format = VK_FORMAT_R32G32_SFLOAT;
    attributes[0].offset = offsetof(Vertex, pos);
    // location 1 -> vec3 颜色
    attributes[1].binding = 0;
    attributes[1].location = 1;
    attributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attributes[1].offset = offsetof(Vertex, color);
    return attributes;
  }
};

inline const std::array<Vertex, 3> kVertices = {{
    {{0.0f, -0.5f}, {1.0f, 0.0f, 0.0f}},  // 上, 红
    {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},   // 右下, 绿
    {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},  // 左下, 蓝
}};

// ---------------------------------------------------------------------------
// 所有 Vulkan 对象都放在这里，方便传参和统一清理
// ---------------------------------------------------------------------------

struct App {
  SDL_Window *window = nullptr;
  bool quitRequested = false;

  VkInstance instance = VK_NULL_HANDLE;
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;
  VkQueue graphicsQueue = VK_NULL_HANDLE;
  VkQueue presentQueue = VK_NULL_HANDLE;
  uint32_t graphicsFamily = UINT32_MAX;
  uint32_t presentFamily = UINT32_MAX;

  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat swapchainFormat = VK_FORMAT_UNDEFINED;
  VkExtent2D swapchainExtent{};
  std::vector<VkImage> swapchainImages;
  std::vector<VkImageView> swapchainImageViews;
  std::vector<VkFramebuffer> framebuffers;

  // 多重采样: 渲染先画到这张 MSAA 图像，再由 render pass resolve 到交换链图像。
  // 它的尺寸依赖交换链，所以要跟着交换链一起重建。
  VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_1_BIT;
  VkImage msaaImage = VK_NULL_HANDLE;
  VkDeviceMemory msaaImageMemory = VK_NULL_HANDLE;
  VkImageView msaaImageView = VK_NULL_HANDLE;

  VkRenderPass renderPass = VK_NULL_HANDLE;
  VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
  VkPipeline pipeline = VK_NULL_HANDLE;

  // 顶点缓冲，存在设备本地内存里
  VkBuffer vertexBuffer = VK_NULL_HANDLE;
  VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
  uint32_t vertexCount = static_cast<uint32_t>(kVertices.size());

  VkCommandPool commandPool = VK_NULL_HANDLE;
  std::array<VkCommandBuffer, kMaxFramesInFlight> commandBuffers{};
  std::array<VkSemaphore, kMaxFramesInFlight> imageAvailable{};
  std::array<VkFence, kMaxFramesInFlight> inFlightFences{};
  // 注意: 这个信号量按 swapchain image 索引，不是按帧槽位。
  // 呈现操作绑定在 image 上，若按帧槽位复用，可能在该 image 尚未被重新获取时
  // 就重复使用同一个信号量而被校验层报 VUID-vkQueueSubmit-pSignalSemaphores-00067
  std::vector<VkSemaphore> renderFinished;
  uint32_t currentFrame = 0;
  bool framebufferResized = false;
};

// ---------------------------------------------------------------------------
// context.cpp: Instance / Surface / 物理设备 / 逻辑设备
// ---------------------------------------------------------------------------

void createInstance(App &app);
void createSurface(App &app);
void pickPhysicalDevice(App &app);
void createLogicalDevice(App &app);

// ---------------------------------------------------------------------------
// swapchain.cpp: 交换链及其依附资源
// ---------------------------------------------------------------------------

void createSwapchain(App &app);
void createImageViews(App &app);
void createFramebuffers(App &app);
VkSampleCountFlagBits chooseSampleCount(App &app);
void createMsaaImage(App &app);
void destroyMsaaImage(App &app);
void cleanupSwapchain(App &app);
void recreateSwapchain(App &app);

// ---------------------------------------------------------------------------
// pipeline.cpp: RenderPass / Pipeline
// ---------------------------------------------------------------------------

void createRenderPass(App &app);
void createGraphicsPipeline(App &app);

// ---------------------------------------------------------------------------
// resources.cpp: 命令缓冲、同步对象、顶点缓冲
// ---------------------------------------------------------------------------

void createCommandBuffers(App &app);
void createSyncObjects(App &app);
void createRenderFinishedSemaphores(App &app);
void createVertexBuffer(App &app);

// 在显存类型里挑一个同时满足 typeFilter 和所需属性(可见/本地等)的
uint32_t findMemoryType(App &app, uint32_t typeFilter,
                        VkMemoryPropertyFlags properties);

// ---------------------------------------------------------------------------
// renderer.cpp: 每帧的绘制
// ---------------------------------------------------------------------------

void drawFrame(App &app);

// ---------------------------------------------------------------------------
// app.cpp: 启动流程与清理
// ---------------------------------------------------------------------------

void run(App &app);
void cleanup(App &app);

}  // namespace vkapp
