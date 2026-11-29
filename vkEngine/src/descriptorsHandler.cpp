#include "vkEngine/pipelineBuilder.hpp"
#define VMA_STATIC_VULKAN_FUNCTIONS 0
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1
#define VK_NO_PROTOTYPES
#include "vk_mem_alloc.hpp"
#include <vkEngine/descriptorsHandler.hpp>
namespace vkEngine {
void DescritorsHandler::createDescriptorSets(vk::Device &device, vk::DescriptorSet &set, const int setsNumber,
																						 const vk::DescriptorSetLayout layout) {

	std::vector<vk::DescriptorSetLayout> layouts(setsNumber, layout);
	vk::DescriptorSetAllocateInfo allocInfo{.descriptorPool = this->_descriptorPool,
																					.descriptorSetCount = static_cast<uint32_t>(layouts.size()),
																					.pSetLayouts = layouts.data()};
	auto sets = device.allocateDescriptorSets(allocInfo);
	for (int i = 0; i < setsNumber; i++) {
		this->framesInFlight[i].descriptorSet = sets[i];
		vk::DescriptorBufferInfo bufferInfo{.buffer = this->framesInFlight[i].uniformBuffer.buffer,
																				.offset = 0,
																				.range = sizeof(UniformBufferObject)};
		vk::WriteDescriptorSet descriptorWrite{.dstSet = this->framesInFlight[i].descriptorSet,
																					 .dstBinding = 0,
																					 .dstArrayElement = 0,
																					 .descriptorCount = 1,
																					 .descriptorType = vk::DescriptorType::eUniformBuffer,
																					 .pBufferInfo = &bufferInfo};
		device.updateDescriptorSets(descriptorWrite, {});
	}
}
void DescritorsHandler::createDescriptorPool(vk::Device &device, const uint32_t descriptorCount) {
	vk::DescriptorPoolSize poolSize{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = descriptorCount};
	vk::DescriptorPoolCreateInfo poolInfo{.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
																				.maxSets = descriptorCount,
																				.poolSizeCount = 1,
																				.pPoolSizes = &poolSize};
	this->_descriptorPool = device.createDescriptorPool(poolInfo);
}
BARBuffer DescritorsHandler::createUniformBuffers(const UniformBufferObject &ubo, const int bufferNumber,
																									BufferHandler &bufferHandler) {
	vk::DeviceSize size = sizeof(ubo);
	auto buffer = bufferHandler.createBARBuffer(
			size, vk::BufferUsageFlagBits::eUniformBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent,
			vma::AllocationCreateFlagBits::eHostAccessSequentialWrite |
					vma::AllocationCreateFlagBits::eHostAccessAllowTransferInstead | vma::AllocationCreateFlagBits::eMapped,
			vma::MemoryUsage::eAuto);
	return buffer;
}
} // namespace vkEngine
