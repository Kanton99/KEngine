#ifndef DESCRIPTORS_HANDLER_HPP
#define DESCRIPTORS_HANDLER_HPP

#include "vkEngine/bufferHandling.hpp"
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include "vkEngine/pipelineBuilder.hpp"
#include <vulkan/vulkan.hpp>
namespace vkEngine {
class DescritorsHandler {
	vk::DescriptorPool _descriptorPool;

public:
	std::vector<vk::DescriptorSet> createDescriptorSets(vk::Device &device, const int setsNumber,
																											const vk::DescriptorSetLayout layout);
	BARBuffer createUniformBuffers(const UniformBufferObject &ubo, BufferHandler &bufferHandler);
	void createDescriptorPool(vk::Device &device, const uint32_t descriptorCount);
	void writeDescriptorSet(vk::Device device, vk::DescriptorSet &descriptorSet, vk::Buffer &buffer, vk::DeviceSize size,
													vk::DescriptorType type);
};
} // namespace vkEngine
#endif
