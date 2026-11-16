# Vulkan-Test

学习 Vulkan 的 demo，由 deepseek 生成

## 代码结构

| 文件 | 内容 |
| --- | --- |
| `main.cpp` | 程序入口，负责异常捕获与资源清理 |
| `src/app.h` | 公共数据结构 (`Vertex` / `App`) 与各模块接口声明 |
| `src/context.cpp` | Instance / Surface / 物理设备 / 逻辑设备 |
| `src/swapchain.cpp` | 交换链、图像视图、帧缓冲、MSAA 图像、窗口变化时的重建 |
| `src/pipeline.cpp` | RenderPass 与图形管线 |
| `src/resources.cpp` | 命令池/命令缓冲、同步对象、顶点缓冲 |
| `src/renderer.cpp` | 每帧的命令录制、提交与呈现 |
| `src/app.cpp` | 启动流程、事件处理、主循环与清理 |
