#include "vkEngine/pipelineBuilder.hpp"
#include <vector>
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#define VK_NO_PROTOTYPES
#include "vk_mem_alloc.hpp"
#include <vkEngine/descriptorsHandler.hpp>
namespace vkEngine {
std::vector<vk::DescriptorSet> DescritorsHandler::createDescriptorSets(vk::Device &device, const int setsNumber,
																																			 const vk::DescriptorSetLayout layout) {

	std::vector<vk::DescriptorSetLayout> layouts(setsNumber, layout);
	vk::DescriptorSetAllocateInfo allocInfo{.descriptorPool = this->_descriptorPool,
																					.descriptorSetCount = static_cast<uint32_t>(layouts.size()),
																					.pSetLayouts = layouts.data()};
	return device.allocateDescriptorSets(allocInfo);
	// for (int i = 0; i < setsNumber; i++) {
	// 	this->framesInFlight[i].descriptorSet = sets[i];
	// 	vk::DescriptorBufferInfo bufferInfo{.buffer = this->framesInFlight[i].uniformBuffer.buffer,
	// 																			.offset = 0,
	// 																			.range = sizeof(UniformBufferObject)};
	// 	vk::WriteDescriptorSet descriptorWrite{.dstSet = this->framesInFlight[i].descriptorSet,
	// 																				 .dstBinding = 0,
	// 																				 .dstArrayElement = 0,
	// 																				 .descriptorCount = 1,
	// 																				 .descriptorType = vk::DescriptorType::eUniformBuffer,
	// 																				 .pBufferInfo = &bufferInfo};
	// 	device.updateDescriptorSets(descriptorWrite, {});
	// }
}

void DescritorsHandler::writeDescriptorSet(vk::Device device, vk::DescriptorSet &descriptorSet, vk::Buffer &buffer,
																					 vk::DeviceSize size, vk::DescriptorType /*type*/) {

	vk::DescriptorBufferInfo bufferInfo{.buffer = buffer, .offset = 0, .range = size};
	vk::WriteDescriptorSet descriptorWrite{.dstSet = descriptorSet,
																				 .dstBinding = 0,
																				 .dstArrayElement = 0,
																				 .descriptorCount = 1,
																				 .descriptorType = vk::DescriptorType::eUniformBuffer,
																				 .pBufferInfo = &bufferInfo};
	device.updateDescriptorSets(descriptorWrite, {});
}

void DescritorsHandler::createDescriptorPool(vk::Device &device, const uint32_t descriptorCount) {
	vk::DescriptorPoolSize poolSize{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = descriptorCount};
	vk::DescriptorPoolCreateInfo poolInfo{.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
																				.maxSets = descriptorCount,
																				.poolSizeCount = 1,
																				.pPoolSizes = &poolSize};
	this->_descriptorPool = device.createDescriptorPool(poolInfo);
}
MappedBuffer DescritorsHandler::createUniformBuffers(const UniformBufferObject &ubo, BufferHandler &bufferHandler) {
	vk::DeviceSize size = sizeof(ubo);
	auto buffer = bufferHandler.createMappedBuffer(
			size, vk::BufferUsageFlagBits::eUniformBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vma::AllocationCreateFlagBits::eHostAccessSequentialWrite |
					vma::AllocationCreateFlagBits::eHostAccessAllowTransferInstead | vma::AllocationCreateFlagBits::eMapped,
			vma::MemoryUsage::eAuto);
	return buffer;
}
} // namespace vkEngine
