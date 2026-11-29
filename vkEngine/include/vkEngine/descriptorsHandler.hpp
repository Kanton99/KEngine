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
	// void createDescriptorSets();
	BARBuffer createUniformBuffers(const UniformBufferObject &ubo, const int bufferNumber, BufferHandler &bufferHandler);
	void createDescriptorPool(vk::Device &device, const uint32_t descriptorCount);
};
} // namespace vkEngine
#endif
