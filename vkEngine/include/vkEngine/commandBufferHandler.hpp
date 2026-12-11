#ifndef COMMAND_BUFFER_HANDLER_HPP
#define COMMAND_BUFFER_HANDLER_HPP

#include <cstdint>
#include <vulkan/vulkan.hpp>
namespace vkEngine {
class CommandBufferHandler {

public:
	CommandBufferHandler() = default;
	CommandBufferHandler(const CommandBufferHandler &) = default;
	CommandBufferHandler(CommandBufferHandler &&) = default;
	CommandBufferHandler &operator=(const CommandBufferHandler &) = default;
	CommandBufferHandler &operator=(CommandBufferHandler &&) = default;
	~CommandBufferHandler() = default;

	void createCommandPool(vk::Device &device, uint32_t queueIndex);
	vk::CommandBuffer allocateCommandBuffer(vk::Device &device, vk::CommandBufferLevel level);

	vk::CommandBuffer beginSingleTimeCommands(vk::Device &device);
	void endSingleTimeCommans(vk::Queue &queue, vk::CommandBuffer &commandBuffer);

private:
	vk::CommandPool _commandPool;
	vk::CommandPool _oneTimeCommitPool;
};
} // namespace vkEngine
//

#endif // !COMMAND_BUFFER_HANDLER_HPP
