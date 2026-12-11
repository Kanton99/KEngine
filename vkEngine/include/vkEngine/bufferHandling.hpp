#ifndef VKENGINE_BUFFER_HANDLING
#define VKENGINE_BUFFER_HANDLING
#include <vulkan/vulkan.hpp>
#define VMA_STATIC_VULKAN_FUNCTIONS 0	 // NOLINT(cppcoreguidelines-macro-usage)
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 1 // NOLINT(cppcoreguidelines-macro-usage)
#define VK_NO_PROTOTYPES
#include <vk_mem_alloc.hpp>
namespace vkEngine {
struct Buffer {
	vk::Buffer buffer;
	vma::Allocation allocation;
};
struct MappedBuffer : Buffer {
	void *mappedMemory{};
};

class BufferHandler {
public: // MEMBERS
	vma::Allocator allocator;

private: // METHODS
	void copyBuffer(vk::CommandBuffer commandBuffe, vk::Queue transferQueue, vk::Buffer &srcBuffer, vk::Buffer &dstBuffer,
									vk::DeviceSize size);

public: // METHODS
	BufferHandler() :
			allocator{} {}
	BufferHandler(vk::Instance instance, vk::Device device, vk::PhysicalDevice physicalDevice);
	Buffer createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usageFlags, vk::MemoryPropertyFlags properties,
											vma::AllocationCreateFlags allocatorFlags = vma::AllocationCreateFlags{},
											vma::MemoryUsage allocatorUsage = vma::MemoryUsage::eAuto);
	void uploadBufferDataStaged(vk::CommandBuffer commandBuffer, vk::Queue transferQueue, Buffer buffer,
															vk::DeviceSize bufferSize, void *data);
	MappedBuffer createMappedBuffer(vk::DeviceSize size, vk::BufferUsageFlags usageFlags,
																	vk::MemoryPropertyFlags properties,
																	vma::AllocationCreateFlags allocatorFlags = vma::AllocationCreateFlags{},
																	vma::MemoryUsage allocatorUsage = vma::MemoryUsage::eAuto);
	void uploadBARBufferData(vk::CommandBuffer commandBuffer, vk::Queue transferQueue, MappedBuffer buffer,
													 vk::DeviceSize bufferSize, void *data);

	void deleteBuffer(Buffer buffer);
};
} // namespace vkEngine

#endif // !VKENGINE_BUFFER_HANDLING
