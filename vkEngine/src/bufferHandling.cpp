#include "vkEngine/commandBufferHandler.hpp"
#include "vulkan/vulkan.hpp"
#define VMA_IMPLEMENTATION
#include <vkEngine/bufferHandling.hpp>

namespace vkEngine {
BufferHandler::BufferHandler(vk::Instance instance, vk::Device device, vk::PhysicalDevice physicalDevice) {
	auto _funtions = vma::functionsFromDispatchers(VULKAN_HPP_DEFAULT_DISPATCHER);
	vma::AllocatorCreateInfo allocatorInfo{.physicalDevice = physicalDevice,
																				 .device = device,
																				 .pVulkanFunctions = &_funtions,
																				 .instance = instance,
																				 .vulkanApiVersion = vk::ApiVersion14};
	this->allocator = vma::createAllocator(allocatorInfo);
};
Buffer BufferHandler::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usageFlags,
																	 vk::MemoryPropertyFlags properties, vma::AllocationCreateFlags allocatorFlags,
																	 vma::MemoryUsage allocatorUsage) {

	vk::BufferCreateInfo bufferInfo{.size = size, .usage = usageFlags, .sharingMode = vk::SharingMode::eExclusive};
	vma::AllocationCreateInfo allocInfo{.flags = allocatorFlags, .usage = allocatorUsage, .requiredFlags = properties};

	auto [allocation, buffer] = this->allocator.createBuffer(bufferInfo, allocInfo);
	return {.buffer = buffer, .allocation = allocation};
}
void BufferHandler::copyBuffer(vk::CommandBuffer commandBuffer, vk::Queue transferQueue, vk::Buffer &srcBuffer,
															 vk::Buffer &dstBuffer, vk::DeviceSize size) {
	commandBuffer.begin({.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit});
	commandBuffer.copyBuffer(srcBuffer, dstBuffer, vk::BufferCopy(0, 0, size));
	commandBuffer.end();

	transferQueue.submit(vk::SubmitInfo{.commandBufferCount = 1, .pCommandBuffers = &commandBuffer});
	transferQueue.waitIdle();
}
void BufferHandler::uploadBufferDataStaged(vk::CommandBuffer commandBuffer, vk::Queue transferQueue, Buffer buffer,
																					 vk::DeviceSize bufferSize, void *data) {

	auto [stagingBuffer, stagingAllocation] = this->createBuffer(
			bufferSize, vk::BufferUsageFlagBits::eTransferSrc,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vma::AllocationCreateFlagBits::eHostAccessSequentialWrite | vma::AllocationCreateFlagBits::eMapped);
	// auto mappedStagedMemory = this->allocator.mapMemory(stagingAllocation);
	// // TODO try this->allocator.copyMemoryToAllocation(data, stagingAllocation, 0, bufferSize);
	// memcpy(mappedStagedMemory, data, bufferSize);
	// this->allocator.unmapMemory(stagingAllocation);
	this->allocator.copyMemoryToAllocation(data, stagingAllocation, 0, bufferSize);

	this->copyBuffer(commandBuffer, transferQueue, stagingBuffer, buffer.buffer, bufferSize);
	this->allocator.destroyBuffer(stagingBuffer, stagingAllocation);
}

void BufferHandler::deleteBuffer(Buffer buffer) { this->allocator.destroyBuffer(buffer.buffer, buffer.allocation); }

MappedBuffer BufferHandler::createMappedBuffer(vk::DeviceSize size, vk::BufferUsageFlags usageFlags,
																							 vk::MemoryPropertyFlags properties,
																							 vma::AllocationCreateFlags allocatorFlags,
																							 vma::MemoryUsage allocatorUsage) {
	auto buffer = this->createBuffer(size, usageFlags, properties, allocatorFlags, allocatorUsage);
	return {buffer.buffer, buffer.allocation, this->allocator.mapMemory(buffer.allocation)};
}
} // namespace vkEngine
