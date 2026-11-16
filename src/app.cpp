// 启动流程、事件处理、主循环与资源清理

#include "app.h"

#include <iostream>
#include <string>

namespace vkapp {
namespace {

void createWindow(App &app) {
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    throw std::runtime_error(std::string("SDL_Init 失败: ") + SDL_GetError());
  }

  app.window = SDL_CreateWindow("Vulkan Triangle", SDL_WINDOWPOS_CENTERED,
                                SDL_WINDOWPOS_CENTERED, kWidth, kHeight,
                                SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE |
                                    SDL_WINDOW_ALLOW_HIGHDPI);
  if (app.window == nullptr) {
    throw std::runtime_error(std::string("创建窗口失败: ") + SDL_GetError());
  }
}

// 初始化顺序: Instance -> Surface -> 物理设备 -> 逻辑设备
//   -> Swapchain -> RenderPass -> Pipeline -> Framebuffer
//   -> 命令缓冲 + 同步对象 -> 顶点缓冲
void initializeVulkan(App &app) {
  createInstance(app);
  createSurface(app);
  pickPhysicalDevice(app);
  createLogicalDevice(app);
  createSwapchain(app);
  // 采样数要用交换链的格式去查，所以必须放在 createSwapchain 之后
  app.msaaSamples = chooseSampleCount(app);
  createMsaaImage(app);
  createImageViews(app);
  createRenderPass(app);
  createGraphicsPipeline(app);
  createFramebuffers(app);
  createCommandBuffers(app);
  createSyncObjects(app);
  createRenderFinishedSemaphores(app);
  createVertexBuffer(app);  // 需要用到 commandPool，所以要放在 createCommandBuffers 之后
}

void handleEvents(App &app) {
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_QUIT) {
      app.quitRequested = true;
    } else if (event.type == SDL_WINDOWEVENT &&
               event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
      app.framebufferResized = true;
    } else if (event.type == SDL_KEYDOWN &&
               event.key.keysym.sym == SDLK_ESCAPE) {
      app.quitRequested = true;
    }
  }
}

}  // namespace

void run(App &app) {
  createWindow(app);
  initializeVulkan(app);

  std::cout << "渲染中，按 ESC 或关闭窗口退出\n";

  while (!app.quitRequested) {
    handleEvents(app);
    drawFrame(app);
  }

  vkDeviceWaitIdle(app.device);
  std::cout << "退出\n";
}

void cleanup(App &app) {
  if (app.device != VK_NULL_HANDLE) {
    vkDeviceWaitIdle(app.device);

    cleanupSwapchain(app);

    for (uint32_t i = 0; i < kMaxFramesInFlight; ++i) {
      vkDestroySemaphore(app.device, app.imageAvailable[i], nullptr);
      vkDestroyFence(app.device, app.inFlightFences[i], nullptr);
    }

    if (app.vertexBuffer != VK_NULL_HANDLE) {
      vkDestroyBuffer(app.device, app.vertexBuffer, nullptr);
    }
    if (app.vertexBufferMemory != VK_NULL_HANDLE) {
      vkFreeMemory(app.device, app.vertexBufferMemory, nullptr);
    }

    if (app.commandPool != VK_NULL_HANDLE) {
      vkDestroyCommandPool(app.device, app.commandPool, nullptr);
    }
    if (app.pipeline != VK_NULL_HANDLE) {
      vkDestroyPipeline(app.device, app.pipeline, nullptr);
    }
    if (app.pipelineLayout != VK_NULL_HANDLE) {
      vkDestroyPipelineLayout(app.device, app.pipelineLayout, nullptr);
    }
    if (app.renderPass != VK_NULL_HANDLE) {
      vkDestroyRenderPass(app.device, app.renderPass, nullptr);
    }

    vkDestroyDevice(app.device, nullptr);
  }

  if (app.surface != VK_NULL_HANDLE) {
    vkDestroySurfaceKHR(app.instance, app.surface, nullptr);
  }
  if (app.instance != VK_NULL_HANDLE) {
    vkDestroyInstance(app.instance, nullptr);
  }
  if (app.window != nullptr) {
    SDL_DestroyWindow(app.window);
  }
  SDL_Quit();
}

}  // namespace vkapp
