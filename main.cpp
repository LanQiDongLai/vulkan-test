// Vulkan + SDL2 绘制一个三角形的完整最小样例
//
// 初始化顺序:
//   SDL 窗口 -> Instance -> Surface -> 物理设备 -> 逻辑设备
//   -> Swapchain -> RenderPass -> Pipeline -> Framebuffer
//   -> 命令缓冲 + 同步对象 -> 顶点缓冲 -> 渲染循环
//
// 顶点数据 (位置/颜色) 由 CPU 端在 kVertices 里定义，通过暂存缓冲上传到
// 设备本地的顶点缓冲，再在命令缓冲里绑定给管线。
//
// 多重采样: 渲染先写进 4x MSAA 图像，render pass 结束时自动 resolve
// 到交换链图像上，从而消掉三角形边缘的锯齿。
//
// 代码按职责拆分在 src/ 下:
//   src/app.h       公共数据结构 (Vertex/App) 与各模块接口
//   src/context.cpp Instance / Surface / 物理设备 / 逻辑设备
//   src/swapchain.cpp 交换链、图像视图、帧缓冲、MSAA 图像
//   src/pipeline.cpp  RenderPass 与图形管线
//   src/resources.cpp 命令缓冲、同步对象、顶点缓冲
//   src/renderer.cpp  每帧的命令录制、提交与呈现
//   src/app.cpp       启动流程、事件处理、主循环、清理
//
// 编译: cmake -B build && cmake --build build
// 运行: ./build/main

#include "app.h"

#include <exception>
#include <iostream>

int main() {
  vkapp::App app;
  try {
    vkapp::run(app);
  } catch (const std::exception &e) {
    std::cerr << "错误: " << e.what() << "\n";
    vkapp::cleanup(app);
    return 1;
  }
  vkapp::cleanup(app);
  return 0;
}
