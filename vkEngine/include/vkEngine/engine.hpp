#ifndef VK_ENGINE
#define VK_ENGINE
#include "cleanupStruct.hpp"
#include "vkEngine/commandBufferHandler.hpp"
#include "vkEngine/descriptorsHandler.hpp"
#include "vkEngine/pipelineBuilder.hpp"
#include "vkEngine/swapchainBuilder.hpp"
#include <SDL3/SDL_video.h>
#include <cstdint>
#include <memory>
#include <vector>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
#include <vulkan/vulkan.hpp>
VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE
#include "vkEngine/bufferHandling.hpp"
#include <vkEngine/framesInFlight.hpp>
#include <vkEngine/structs/vertex.hpp>

namespace vkEngine {
#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

constexpr int MAX_FRAMES_IN_FLIGHT = 2;
class vkEngine {
public:
	std::vector<Vertex> vertices;	 // NOLINT(misc-non-private-member-variables-in-classes) Because temporary
	std::vector<uint16_t> indeces; // NOLINT(misc-non-private-member-variables-in-classes) Because temporary
	UniformBufferObject ubo;			 // NOLINT(misc-non-private-member-variables-in-classes) Because temporary

public:
	explicit vkEngine(std::shared_ptr<SDL_Window> window);
	vkEngine(vkEngine &&) = delete;
	vkEngine(const vkEngine &) = delete;
	vkEngine &operator=(vkEngine &&) = delete;
	vkEngine &operator=(const vkEngine &) = delete;
	~vkEngine() = default;

	void init();

	void draw();

	void cleanup();

	void invalidateSwapchain();
	void updateUniformBuffer();

private:
	void _createInstance();
	void _checkExtensions(std::vector<const char *> extensions);
	void _checkLayers(std::vector<char const *> layers);
	void _pickPhysicalDevice();
	void _createLogicalDevice();
	void _createSurface();
	void _createSwapchain();
	void _createImageViews();
	void _createGraphicsPipeline();
	void _creteCommandBuffer();
	void _recordCommandBuffer(uint32_t imageIndex);
	void _createSyncObjects();
	void _recreateSwapchain();
	void _cleanupSwapchain();
	// std::pair<vk::Buffer, vma::Allocation> _createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usageFlags,
	// 																										 vk::MemoryPropertyFlags properties,
	// 																										 vma::AllocationCreateFlags allocatorFlags,
	// 																										 vma::MemoryUsage allocatorUsage);
	void _createVertexBuffer();
	void _createIndexBuffer();
	void _createUniformBuffers();
	void _createDescriptorPool();
	void _createDescriptorSets();

private:
	vk::Instance _instance = nullptr;
	std::shared_ptr<SDL_Window> _window;
	const std::vector<char const *> _validationLayers = {"VK_LAYER_KHRONOS_validation"};

	vk::PhysicalDevice _physicalDevice;
	vk::Device _device;
	vk::Queue _graphicsQueue;
	uint32_t _graphicsQueueIndex;
	vk::Queue _transferQueue;
	uint32_t _transferQueueIndex;

	vk::SurfaceKHR _surface;

	SwapchainData _swapchain;

	vk::PipelineLayout _graphicsPipelineLayout;
	vk::Pipeline _graphicsPipeline;

	CommandBufferHandler _commandBufferHandler;
	vk::CommandBuffer _graphicsCommandBuffer;

	// Synchronization objects
	vk::Semaphore presentCompleteSemaphore = nullptr;
	vk::Semaphore renderFinishedSemaphore = nullptr;
	vk::Fence drawFence = nullptr;

	uint32_t frameIndex{0};
	std::vector<FrameInFlight> framesInFlight;

	std::unique_ptr<CleanupQueue> _cleanupQueue;
	// vma::Allocator _allocator;

	// vk::Buffer vertextBuffer;
	// vma::Allocation vertexAllocation;
	BufferHandler _bufferHandler;
	Buffer _vertexBuffer;
	Buffer _indexBuffer;

	DescritorsHandler _descriptorHandler;
	// vk::DescriptorPool descriptorPool;
	vk::DescriptorSetLayout descriptorSetLayout;
};
} // namespace vkEngine
#endif
