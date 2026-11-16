// 每帧的绘制: 录制命令缓冲、提交、呈现

#include "app.h"

#include <string>

namespace vkapp {
namespace {

void recordCommandBuffer(App &app, VkCommandBuffer commandBuffer,
                         uint32_t imageIndex) {
  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  VK_CHECK(vkBeginCommandBuffer(commandBuffer, &beginInfo));

  VkClearValue clearColor{};
  clearColor.color = {{0.05f, 0.05f, 0.08f, 1.0f}};

  VkRenderPassBeginInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  renderPassInfo.renderPass = app.renderPass;
  renderPassInfo.framebuffer = app.framebuffers[imageIndex];
  renderPassInfo.renderArea.offset = {0, 0};
  renderPassInfo.renderArea.extent = app.swapchainExtent;
  renderPassInfo.clearValueCount = 1;
  renderPassInfo.pClearValues = &clearColor;

  vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
  vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, app.pipeline);

  VkViewport viewport{};
  viewport.x = 0.0f;
  viewport.y = 0.0f;
  viewport.width = static_cast<float>(app.swapchainExtent.width);
  viewport.height = static_cast<float>(app.swapchainExtent.height);
  viewport.minDepth = 0.0f;
  viewport.maxDepth = 1.0f;
  vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

  VkRect2D scissor{};
  scissor.offset = {0, 0};
  scissor.extent = app.swapchainExtent;
  vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

  // 绑定顶点缓冲: binding 0, 从偏移 0 开始读
  const VkDeviceSize vertexBufferOffset = 0;
  vkCmdBindVertexBuffers(commandBuffer, 0, 1, &app.vertexBuffer,
                         &vertexBufferOffset);

  // 绘制顶点缓冲里的所有顶点
  vkCmdDraw(commandBuffer, app.vertexCount, 1, 0, 0);

  vkCmdEndRenderPass(commandBuffer);
  VK_CHECK(vkEndCommandBuffer(commandBuffer));
}

}  // namespace

void drawFrame(App &app) {
  // 等待上一轮使用该槽位的帧结束
  VK_CHECK(vkWaitForFences(app.device, 1, &app.inFlightFences[app.currentFrame],
                           VK_TRUE, UINT64_MAX));

  uint32_t imageIndex = 0;
  const VkResult acquireResult = vkAcquireNextImageKHR(
      app.device, app.swapchain, UINT64_MAX, app.imageAvailable[app.currentFrame],
      VK_NULL_HANDLE, &imageIndex);
  if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR) {
    recreateSwapchain(app);
    return;
  }
  if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR) {
    throw std::runtime_error("vkAcquireNextImageKHR 失败: " +
                             std::to_string(static_cast<int>(acquireResult)));
  }

  VK_CHECK(vkResetFences(app.device, 1, &app.inFlightFences[app.currentFrame]));

  VkCommandBuffer commandBuffer = app.commandBuffers[app.currentFrame];
  VK_CHECK(vkResetCommandBuffer(commandBuffer, 0));
  recordCommandBuffer(app, commandBuffer, imageIndex);

  const VkSemaphore waitSemaphores[] = {app.imageAvailable[app.currentFrame]};
  const VkPipelineStageFlags waitStages[] = {
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
  const VkSemaphore signalSemaphores[] = {app.renderFinished[imageIndex]};

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = waitSemaphores;
  submitInfo.pWaitDstStageMask = waitStages;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffer;
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = signalSemaphores;

  VK_CHECK(vkQueueSubmit(app.graphicsQueue, 1, &submitInfo,
                         app.inFlightFences[app.currentFrame]));

  VkPresentInfoKHR presentInfo{};
  presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = signalSemaphores;
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = &app.swapchain;
  presentInfo.pImageIndices = &imageIndex;

  const VkResult presentResult = vkQueuePresentKHR(app.presentQueue, &presentInfo);
  if (presentResult == VK_ERROR_OUT_OF_DATE_KHR ||
      presentResult == VK_SUBOPTIMAL_KHR || app.framebufferResized) {
    app.framebufferResized = false;
    recreateSwapchain(app);
  } else if (presentResult != VK_SUCCESS) {
    throw std::runtime_error("vkQueuePresentKHR 失败: " +
                             std::to_string(static_cast<int>(presentResult)));
  }

  app.currentFrame = (app.currentFrame + 1) % kMaxFramesInFlight;
}

}  // namespace vkapp
