#include "vulkan/vulkan.hpp"
#include <vkEngine/commandBufferHandler.hpp>
namespace vkEngine {
void CommandBufferHandler::createCommandPool(vk::Device &device, uint32_t queueIndex) {
	vk::CommandPoolCreateInfo poolInfo{
			.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
			.queueFamilyIndex = queueIndex,
	};

	this->_commandPool = device.createCommandPool(poolInfo);
}
vk::CommandBuffer CommandBufferHandler::allocateCommandBuffer(vk::Device &device, vk::CommandBufferLevel level) {
	vk::CommandBufferAllocateInfo allocInfo{
			.commandPool = this->_commandPool,
			.level = level,
			.commandBufferCount = 1,
	};
	return device.allocateCommandBuffers(allocInfo).front();
}

vk::CommandBuffer CommandBufferHandler::beginSingleTimeCommands(vk::Device &device) {
	vk::CommandBufferAllocateInfo allocInfo{.commandPool = this->_commandPool,
																					.level = vk::CommandBufferLevel::ePrimary,
																					.commandBufferCount = 1};

	vk::CommandBuffer commandBuffer = device.allocateCommandBuffers(allocInfo).front();
	vk::CommandBufferBeginInfo beginInfo{.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit};

	commandBuffer.begin(beginInfo);
	return std::move(commandBuffer);
}

void CommandBufferHandler::endSingleTimeCommans(vk::Queue &queue, vk::CommandBuffer &commandBuffer) {
	commandBuffer.end();

	vk::SubmitInfo submitInfo{.commandBufferCount = 1, .pCommandBuffers = &commandBuffer};
	queue.submit(submitInfo, nullptr);
	queue.waitIdle();
}
} // namespace vkEngine
