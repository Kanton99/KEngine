#include "SDL3/SDL_error.h"
#include "SDL3/SDL_surface.h"
#include "SDL3/SDL_vulkan.h"
#include "vkEngine/bufferHandling.hpp"
#include "vkEngine/pipelineBuilder.hpp"
#include "vkEngine/swapchainBuilder.hpp"
#include "vkEngine/utils.hpp"
#include "vk_mem_alloc_enums.hpp"
#include "vulkan/vulkan.hpp"
#include <SDL3_image/SDL_image.h>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <glm/ext.hpp>
#include <iostream>
#include <map>
#include <print>
#include <stdexcept>
#include <tuple>
#include <vkEngine/engine.hpp>
#include <vulkan/vulkan.hpp>

namespace vkEngine {
vkEngine::vkEngine(std::shared_ptr<SDL_Window> window) :
		_window(std::move(window)),
		_cleanupQueue(std::make_unique<CleanupQueue>()),
		_commandBufferHandler{},
		_bufferHandler{},
		ubo{},
		_graphicsQueueIndex{0},
		_transferQueueIndex{0} {
	this->_framesInFlight.resize(2);
}

void vkEngine::init() {
	this->_createInstance();
	this->_createSurface();
	this->_pickPhysicalDevice();
	this->_createLogicalDevice();
	this->_bufferHandler = BufferHandler(this->_instance, this->_device, this->_physicalDevice);
	this->_createSwapchain();
	// TODO: da passare alla creazione di swapchain
	for (auto const &image : this->_swapchain.images) {
		const auto imageView = this->_createImageView(image, this->_swapchain.surfaceFormat.format);
		this->_swapchain.imageViews.push_back(imageView);
	}
	this->_createGraphicsPipeline();
	this->_creteCommandBuffer();
	this->_createSyncObjects();

	this->_createTextureImage();
	this->_createTextureImageView();
	this->_createTextureSampler();

	this->_createVertexBuffer();
	this->_createIndexBuffer();
	this->_createUniformBuffers();
	this->_createDescriptorPool();
	this->_createDescriptorSets();

	std::cout << "Rendering engine initialization complete\n";
}
void vkEngine::draw() {
	this->_device.waitIdle();
	auto fenceResult = this->_device.waitForFences(this->_framesInFlight.at(_frameIndex).drawFence, vk::True, UINT32_MAX);
	if (fenceResult != vk::Result::eSuccess) {
		throw std::runtime_error("Failed to wait for fence");
	}
	auto [result, imageIndex] = this->_device.acquireNextImageKHR(this->_swapchain.swapchain, UINT32_MAX,
																																this->_framesInFlight.at(_frameIndex).presentComplete);
	if (result == vk::Result::eErrorOutOfDateKHR) {
		this->_recreateSwapchain();
		return;
	}
	if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
		assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
		throw std::runtime_error("Failed to acquire next swapcain image");
	}

	this->_device.resetFences(this->_framesInFlight.at(_frameIndex).drawFence);
	this->_recordCommandBuffer(imageIndex);

	const vk::PipelineStageFlags waitDestinationStageMask{vk::PipelineStageFlagBits::eColorAttachmentOutput};
	const vk::SubmitInfo submitInfo{.waitSemaphoreCount = 1,
																	.pWaitSemaphores = &this->_framesInFlight.at(_frameIndex).presentComplete,
																	.pWaitDstStageMask = &waitDestinationStageMask,
																	.commandBufferCount = 1,
																	.pCommandBuffers = &this->_framesInFlight.at(_frameIndex).commandBuffer,
																	.signalSemaphoreCount = 1,
																	.pSignalSemaphores = &this->_framesInFlight.at(_frameIndex).renderFinishedSemaphore};

	this->_graphicsQueue.submit(submitInfo, this->_framesInFlight.at(_frameIndex).drawFence);

	const vk::PresentInfoKHR presentInfo{.waitSemaphoreCount = 1,
																			 .pWaitSemaphores =
																					 &this->_framesInFlight.at(_frameIndex).renderFinishedSemaphore,
																			 .swapchainCount = 1,
																			 .pSwapchains = &this->_swapchain.swapchain,
																			 .pImageIndices = &imageIndex};

	result = this->_graphicsQueue.presentKHR(presentInfo);
	if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR))
		this->_recreateSwapchain();
	else if (result != vk::Result::eSuccess)
		throw std::runtime_error("Failed to present image");
	_frameIndex = (_frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}
void vkEngine::cleanup() {
	this->_device.waitIdle();
	this->_cleanupSwapchain();
	this->_cleanupQueue->flush();
}

void vkEngine::_createInstance() {
	if constexpr (VULKAN_HPP_DISPATCH_LOADER_DYNAMIC == 1) {
		VULKAN_HPP_DEFAULT_DISPATCHER.init();
	}
	constexpr vk::ApplicationInfo appInfo{.pApplicationName = "Hello triangle",
																				.applicationVersion = VK_MAKE_VERSION(0, 0, 1),
																				.pEngineName = "vkEngine",
																				.engineVersion = VK_MAKE_VERSION(0, 0, 1),
																				.apiVersion = vk::ApiVersion14};

	uint32_t extensionCount{0};
	auto extensionsC{SDL_Vulkan_GetInstanceExtensions(&extensionCount)};
	if (!extensionsC) {
		std::cerr << "Failed to get window extensions: " << SDL_GetError() << std::endl;
	}
	std::vector extensions(extensionsC, extensionsC + extensionCount); // NOLINT Required to do
#ifndef NDEBUG
	std::println("Number of extensions: {}", extensionCount);
	for (uint32_t i = 0; i < extensionCount; i++) {
		auto extension{extensions.at(i)};
		std::println("[DEBUG] {}", extension);
	}

	this->_checkLayers(this->_validationLayers);
#endif
	this->_checkExtensions(extensions);

	vk::InstanceCreateInfo createInfo{.pApplicationInfo = &appInfo,
																		.enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
																		.ppEnabledExtensionNames = extensions.data()};
	if constexpr (enableValidationLayers) {
		createInfo.ppEnabledLayerNames = this->_validationLayers.data();
		createInfo.enabledLayerCount = static_cast<uint32_t>(this->_validationLayers.size());
	}

	this->_instance = vk::createInstance(createInfo);
	if constexpr (VULKAN_HPP_DISPATCH_LOADER_DYNAMIC == 1) {
		VULKAN_HPP_DEFAULT_DISPATCHER.init(this->_instance);
	}
}

void vkEngine::_checkExtensions(std::vector<const char *> extensions) {
	std::cout << "Check required extensions support\n";
	const auto extensionProperties = vk::enumerateInstanceExtensionProperties();
	const auto unsupportedPropertyIt =
			std::ranges::find_if(extensions, [&extensionProperties](auto const &requiredExtension) -> bool {
				return std::ranges::none_of(extensionProperties, [requiredExtension](auto const &extensionProperty) -> bool {
					return strcmp(extensionProperty.extensionName, requiredExtension) == 0;
				});
			});
	if (unsupportedPropertyIt != extensions.end()) {
		throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedPropertyIt));
	}
}

void vkEngine::_checkLayers(std::vector<char const *> layers) {
	std::cout << "Check required validation layers support\n";
	auto instanceLayerProperties{vk::enumerateInstanceLayerProperties()};
	const auto unsupportedLayerIt{std::ranges::find_if(layers, [&instanceLayerProperties](auto const &layer) -> bool {
		return std::ranges::none_of(instanceLayerProperties, [layer](auto const &layerProperty) -> bool {
			return strcmp(layerProperty.layerName, layer) == 0;
		});
	})};
	if (unsupportedLayerIt != layers.end()) {
		throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
	}
}

void vkEngine::_pickPhysicalDevice() {
	std::cout << "Selecting physical device to use\n";
	const auto physicalDevices{this->_instance.enumeratePhysicalDevices()};
	if (physicalDevices.empty())
		throw std::runtime_error("Failed to find GPUs with vulkan suppoert!");

	std::multimap<int, vk::PhysicalDevice> candidates;
	for (const auto physicalDevice : physicalDevices) {
		const auto deviceProperties{physicalDevice.getProperties()};
		const auto deviceFeatures{physicalDevice.getFeatures()};
		uint32_t score = 0;

		if (deviceProperties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu) // Big prefrence on discrete GPUs
			score += 1000; // NOLINT(cppcoreguidelines-avoid-magic-numbers) no need for variable

		score += deviceProperties.limits.maxImageDimension2D;

		if (!(deviceFeatures.geometryShader && (deviceProperties.apiVersion >= vk::ApiVersion14)))
			continue;

		// Check for graphic queue family
		auto queueFamilies{physicalDevice.getQueueFamilyProperties()};
		const bool supportsGraphics{std::ranges::any_of(queueFamilies, [](auto const &queueFamily) -> bool {
			return !!(queueFamily.queueFlags & vk::QueueFlagBits::eGraphics);
		})};
		if (!supportsGraphics)
			continue;

		// Check for required extensions
		std::vector<const char *> requiredDeviceExtensions = {
				vk::KHRSwapchainExtensionName, vk::KHRShaderDrawParametersExtensionName, vk::KHRSynchronization2ExtensionName};
		auto deviceExtensions{physicalDevice.enumerateDeviceExtensionProperties()};
		const bool supportsAllRequiredGraphicExtensions{
				std::ranges::all_of(requiredDeviceExtensions, [&deviceExtensions](auto const &requiredDeviceExtension) -> bool {
					return std::ranges::any_of(deviceExtensions, [requiredDeviceExtension](auto const &deviceExtension) -> bool {
						return strcmp(deviceExtension.extensionName, requiredDeviceExtension) == 0;
					});
				})};

		if (!supportsAllRequiredGraphicExtensions)
			continue;

		// Check for required Features
		auto features{physicalDevice.getFeatures2<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan14Features,
																							vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT,
																							vk::PhysicalDeviceSynchronization2Features>()};
		const bool suppotsRequiredFeatures{
				features.get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy &&
				features.get<vk::PhysicalDeviceVulkan14Features>().dynamicRenderingLocalRead &&
				features.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState &&
				features.get<vk::PhysicalDeviceSynchronization2Features>().synchronization2};
		if (!suppotsRequiredFeatures)
			continue;

		candidates.insert(std::make_pair(score, physicalDevice));
	}

	if (!candidates.empty() && candidates.rbegin()->first > 0)
		this->_physicalDevice = candidates.rbegin()->second;
	else
		throw std::runtime_error("Failed to find a suitable GPU");
}

void vkEngine::_createLogicalDevice() {
	std::cout << "Creating logical device\n";

	// Setting up queue families creations
	std::vector<vk::QueueFamilyProperties> queueFamilyProperties{this->_physicalDevice.getQueueFamilyProperties()};

	this->_graphicsQueueIndex = ~0; // NOLINT(bugprone-signed-bitwise) needs all 1
	for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++) {
		if ((queueFamilyProperties.at(qfpIndex).queueFlags & vk::QueueFlagBits::eGraphics) &&
				this->_physicalDevice.getSurfaceSupportKHR(qfpIndex, this->_surface)) {
			this->_graphicsQueueIndex = qfpIndex;
			break;
		}
	}

	const float queuePriority{0.5f};
	const vk::DeviceQueueCreateInfo deviceQueueCreateInfo{.queueFamilyIndex = this->_graphicsQueueIndex,
																												.queueCount = 1,
																												.pQueuePriorities = &queuePriority};

	// Getting required device features
	vk::StructureChain<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan13Features,
										 vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
			featureChain = {
					{.features = {.samplerAnisotropy = true}},						// vk::PhysicalDeviceFeatures2
					{.synchronization2 = true, .dynamicRendering = true}, // Enable dynamic rendering from Vulkan 1.3
					{.extendedDynamicState = true}												// Enable extended dynamic state from the extension
	};
	std::vector<const char *> requiredDeviceExtension = {
			vk::KHRSwapchainExtensionName, vk::KHRShaderDrawParametersExtensionName, vk::KHRSynchronization2ExtensionName};

	// Creating logical device
	const vk::DeviceCreateInfo deviceCreateInfo{.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
																							.queueCreateInfoCount = 1,
																							.pQueueCreateInfos = &deviceQueueCreateInfo,
																							.enabledExtensionCount =
																									static_cast<uint32_t>(requiredDeviceExtension.size()),
																							.ppEnabledExtensionNames = requiredDeviceExtension.data()};

	this->_device = this->_physicalDevice.createDevice(deviceCreateInfo);
	this->_cleanupQueue->pushFunction([&]() -> void { this->_device.destroy(); });

	std::cout << "Getting graphics queue\n";
	this->_graphicsQueue = this->_device.getQueue(this->_graphicsQueueIndex, 0);
}

void vkEngine::_createSurface() {
	std::cout << "Creating window surface\n";
	VkSurfaceKHR baseSurface{};
	if (!SDL_Vulkan_CreateSurface(this->_window.get(), static_cast<VkInstance>(this->_instance), nullptr, &baseSurface)) {
		std::cerr << "Failed to create SDL surface: " << SDL_GetError() << std::endl;
	}
	this->_surface = vk::SurfaceKHR{baseSurface};
}

void vkEngine::_createSwapchain() {
	std::cout << "Creating swapchain\n";
	auto surfaceCapabilities = this->_physicalDevice.getSurfaceCapabilitiesKHR(this->_surface);
	auto builder = SwapchainBuilder{surfaceCapabilities};
	this->_swapchain = builder.chooseSwapExtent(*this->_window)
												 .chooseSwapMinImageCount()
												 .chooseSwapSurfaceFormat(this->_physicalDevice.getSurfaceFormatsKHR(this->_surface))
												 .choosePresentMode({vk::PresentModeKHR::eFifo})
												 .buildSwapchain(this->_surface, this->_device);
	this->_swapchain.images = this->_device.getSwapchainImagesKHR(this->_swapchain.swapchain);
}

vk::ImageView vkEngine::_createImageView(vk::Image const &image, vk::Format format) {
	vk::ImageViewCreateInfo imageViewInfo{
			.image = image,
			.viewType = vk::ImageViewType::e2D,
			.format = format,
			.subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = 1, .layerCount = 1}};
	imageViewInfo.setComponents({
			.r = vk::ComponentSwizzle::eIdentity,
			.g = vk::ComponentSwizzle::eIdentity,
			.b = vk::ComponentSwizzle::eIdentity,
			.a = vk::ComponentSwizzle::eIdentity,
	});

	// for (auto const &image : this->_swapchain.images) {
	// 	imageViewInfo.image = image;
	// 	const auto imageView = this->_device.createImageView(imageViewInfo);
	// 	this->_swapchain.imageViews.push_back(imageView);
	// }
	return this->_device.createImageView(imageViewInfo);
}

void vkEngine::_createGraphicsPipeline() {
	std::println("Creating graphics pipeline");
	PipelineBuilder builder{this->_device};
	auto shaderPath = std::filesystem::path("./resources/shaders/slang.spv");
	builder.loadShaderCode(std::filesystem::canonical(shaderPath).string())
			.createShaderModule()
			.createPipelineStage(vk::ShaderStageFlagBits::eVertex, "vertMain")
			.createPipelineStage(vk::ShaderStageFlagBits::eFragment, "fragMain")
			.setViewPortState({.extent = this->_swapchain.extent}, {.extent = this->_swapchain.extent});
	this->_descriptorSetLayout = builder.createDescriptorSetLayout();
	std::tie(this->_graphicsPipeline, this->_graphicsPipelineLayout) = builder.build(this->_swapchain.surfaceFormat);
	std::println("Created Graphics pipeline");
}

void vkEngine::_creteCommandBuffer() {
	std::println("Creating graphics command buffer");
	this->_commandBufferHandler.createCommandPool(this->_device, this->_graphicsQueueIndex);

	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		this->_framesInFlight.at(i).commandBuffer =
				_commandBufferHandler.allocateCommandBuffer(this->_device, vk::CommandBufferLevel::ePrimary);
	}

	std::println("Created graphics command buffer");
}
void vkEngine::_recordCommandBuffer(uint32_t imageIndex) {
	const vk::CommandBufferBeginInfo beginInfo{};
	const auto beginResult = this->_framesInFlight.at(_frameIndex).commandBuffer.begin(&beginInfo);
	if (beginResult != vk::Result::eSuccess)
		throw std::runtime_error("Failed to begin recording command buffer");
	transitionImageLayout(this->_swapchain.images.at(imageIndex), this->_framesInFlight.at(_frameIndex).commandBuffer,
												vk::ImageLayout::eUndefined, vk::ImageLayout::eColorAttachmentOptimal, {},
												vk::AccessFlagBits2::eColorAttachmentWrite, vk::PipelineStageFlagBits2::eColorAttachmentOutput,
												vk::PipelineStageFlagBits2::eColorAttachmentOutput);
	vk::ClearValue clearColor{.color = {std::array<float, 4>{0.f, 0.f, 0.f, 1.f}}};
	const vk::RenderingAttachmentInfo attachmentInfo{.imageView{this->_swapchain.imageViews.at(imageIndex)},
																									 .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
																									 .loadOp = vk::AttachmentLoadOp::eClear,
																									 .storeOp = vk::AttachmentStoreOp::eStore,
																									 .clearValue{clearColor}};

	const vk::RenderingInfo renderingIndo{.renderArea{.offset{.x = 0, .y = 0}, .extent{this->_swapchain.extent}},
																				.layerCount = 1,
																				.colorAttachmentCount = 1,
																				.pColorAttachments = &attachmentInfo};
	this->_framesInFlight.at(_frameIndex).commandBuffer.beginRendering(renderingIndo);

	this->_framesInFlight.at(_frameIndex)
			.commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, this->_graphicsPipeline);

	this->_framesInFlight.at(_frameIndex)
			.commandBuffer.setViewport(0, vk::Viewport{.x = 0.f,
																								 .y = static_cast<float>(this->_swapchain.extent.height),
																								 .width = static_cast<float>(this->_swapchain.extent.width),
																								 .height = -static_cast<float>(this->_swapchain.extent.height),
																								 .minDepth = 0.f,
																								 .maxDepth = 1.f});
	this->_framesInFlight.at(_frameIndex)
			.commandBuffer.setScissor(0,
																vk::Rect2D{.offset = vk::Offset2D{.x = 0, .y = 0}, .extent = this->_swapchain.extent});
	this->_framesInFlight.at(_frameIndex).commandBuffer.bindVertexBuffers(0, {this->_vertexBuffer.buffer}, {0});
	this->_framesInFlight.at(_frameIndex)
			.commandBuffer.bindIndexBuffer(this->_indexBuffer.buffer, 0, vk::IndexType::eUint16);

	this->_framesInFlight.at(_frameIndex)
			.commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, this->_graphicsPipelineLayout, 0,
																				this->_framesInFlight.at(_frameIndex).descriptorSet, nullptr);

	this->_framesInFlight.at(_frameIndex).commandBuffer.drawIndexed(this->indeces.size(), 1, 0, 0, 0);
	this->_framesInFlight.at(_frameIndex).commandBuffer.endRendering();

	transitionImageLayout(this->_swapchain.images.at(imageIndex), this->_framesInFlight.at(_frameIndex).commandBuffer,
												vk::ImageLayout::eColorAttachmentOptimal, vk::ImageLayout::ePresentSrcKHR,
												vk::AccessFlagBits2::eColorAttachmentWrite, {},
												vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eBottomOfPipe);

	this->_framesInFlight.at(_frameIndex).commandBuffer.end();
}

void vkEngine::_createSyncObjects() {
	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		this->_framesInFlight.at(i).presentComplete = this->_device.createSemaphore({});
		this->_framesInFlight.at(i).renderFinishedSemaphore = this->_device.createSemaphore({});
		this->_framesInFlight.at(i).drawFence = this->_device.createFence({.flags = vk::FenceCreateFlagBits::eSignaled});
	}
	this->_cleanupQueue->pushFunction([&]() -> void {
		for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
			this->_framesInFlight.at(i).cleanup(this->_device);
		}
	});
}
void vkEngine::_recreateSwapchain() {
	this->_device.waitIdle();
	std::println("Recreating swapchain");
	this->_cleanupSwapchain();

	this->_createSwapchain();

	for (auto const &image : this->_swapchain.images) {
		const auto imageView = this->_createImageView(image, this->_swapchain.surfaceFormat.format);
		this->_swapchain.imageViews.push_back(imageView);
	}
	// this->_createImageViews();
}

void vkEngine::_cleanupSwapchain() {
	this->_device.destroySwapchainKHR(this->_swapchain.swapchain);
	this->_swapchain.imageViews.clear();
}
void vkEngine::invalidateSwapchain() { this->_recreateSwapchain(); }

void vkEngine::_createVertexBuffer() {
	const vk::DeviceSize bufferSize{sizeof(vertices.at(0)) * vertices.size()};
	this->_vertexBuffer = this->_bufferHandler.createBuffer(
			bufferSize, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal, vma::AllocationCreateFlags{},
			vma::MemoryUsage::eAuto); // TODO capire perché non assume i valori di default
	const auto oneTimeBuffer =
			this->_commandBufferHandler.allocateCommandBuffer(this->_device, vk::CommandBufferLevel::ePrimary);
	this->_bufferHandler.uploadBufferDataStaged(oneTimeBuffer, this->_graphicsQueue, this->_vertexBuffer, bufferSize,
																							vertices.data());
	this->_cleanupQueue->pushFunction([&]() -> void { this->_bufferHandler.deleteBuffer(_vertexBuffer); });
};
void vkEngine::_createIndexBuffer() {
	const vk::DeviceSize bufferSize{sizeof(this->indeces.at(0)) * this->indeces.size()};

	this->_indexBuffer = this->_bufferHandler.createBuffer(
			bufferSize, vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst,
			vk::MemoryPropertyFlagBits::eDeviceLocal, vma::AllocationCreateFlags{}, vma::MemoryUsage::eAuto);
	const auto oneTimeBuffer =
			this->_commandBufferHandler.allocateCommandBuffer(this->_device, vk::CommandBufferLevel::ePrimary);
	this->_bufferHandler.uploadBufferDataStaged(oneTimeBuffer, this->_graphicsQueue, this->_indexBuffer, bufferSize,
																							indeces.data());

	this->_cleanupQueue->pushFunction([&]() -> void { this->_bufferHandler.deleteBuffer(_indexBuffer); });
};

void vkEngine::_createUniformBuffers() {
	const vk::DeviceSize size = sizeof(this->ubo);
	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		this->_framesInFlight.at(i).uniformBuffer =
				this->_descriptorHandler.createUniformBuffers(this->ubo, this->_bufferHandler);
	}
}

void vkEngine::updateUniformBuffer() {
	const static auto startTime = std::chrono::high_resolution_clock::now();

	const auto currTime = std::chrono::high_resolution_clock::now();
	const float time = std::chrono::duration<float, std::chrono::seconds::period>(currTime - startTime).count();

	// NOLINTBEGIN
	this->ubo.model = glm::rotate(glm::mat4(1.f), time * glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
	// this->ubo.model = glm::mat4(1.f);
	this->ubo.view = glm::lookAt(glm::vec3(0.f, 2.f, -2.f), glm::vec3(0.f, 0.f, 0.f), glm::vec3(0.f, 1.f, 0.f));
	this->ubo.proj = glm::perspective(glm::radians(45.f),
																		static_cast<float>(this->_swapchain.extent.width) /
																				static_cast<float>(this->_swapchain.extent.height),
																		0.1f, 10.f);
	// NOLINTEND

	memcpy(this->_framesInFlight.at(_frameIndex).uniformBuffer.mappedMemory, &ubo, sizeof(ubo));
}

void vkEngine::_createDescriptorPool() {
	this->_descriptorHandler.createDescriptorPool(this->_device, MAX_FRAMES_IN_FLIGHT);
}
void vkEngine::_createDescriptorSets() {
	auto sets =
			this->_descriptorHandler.createDescriptorSets(this->_device, MAX_FRAMES_IN_FLIGHT, this->_descriptorSetLayout);
	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		this->_framesInFlight.at(i).descriptorSet = sets.at(i);
		// this->_descriptorHandler.writeDescriptorSet(this->_device, this->_framesInFlight.at(i).descriptorSet,
		// 																						this->_framesInFlight.at(i).uniformBuffer.buffer,
		// 																						sizeof(UniformBufferObject), vk::DescriptorType::eUniformBuffer);
		vk::DescriptorBufferInfo bufferInfo{.buffer = this->_framesInFlight.at(i).uniformBuffer.buffer,
																				.offset = 0,
																				.range = sizeof(UniformBufferObject)};
		vk::DescriptorImageInfo imageInfo{.sampler = this->_textureSampler,
																			.imageView = this->_textureImageView,
																			.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal};
		std::array<vk::WriteDescriptorSet, 2> descriptorWrites{
				{{.dstSet = this->_framesInFlight.at(i).descriptorSet,
					.dstBinding = 0,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType = vk::DescriptorType::eUniformBuffer,
					.pBufferInfo = &bufferInfo},
				 {.dstSet = this->_framesInFlight.at(i).descriptorSet,
					.dstBinding = 1,
					.dstArrayElement = 0,
					.descriptorCount = 1,
					.descriptorType = vk::DescriptorType::eCombinedImageSampler,
					.pImageInfo = &imageInfo}}};
		this->_device.updateDescriptorSets(descriptorWrites, {});
	}
}

std::pair<vk::Image, vma::Allocation> vkEngine::_createImage(uint32_t width, uint32_t height, vk::Format format,
																														 vk::ImageTiling tiling, vk::ImageUsageFlags usage) {
	vk::ImageCreateInfo imageInfo{.imageType = vk::ImageType::e2D,
																.format = format,
																.extent = {.width = width, .height = height, .depth = 1},
																.mipLevels = 1,
																.arrayLayers = 1,
																.samples = vk::SampleCountFlagBits::e1,
																.tiling = tiling,
																.usage = usage,
																.sharingMode = vk::SharingMode::eExclusive};

	auto [allocation, image] = this->_bufferHandler.allocator.createImage(imageInfo, {.usage = vma::MemoryUsage::eAuto});

	return {image, allocation};
}

void vkEngine::_createTextureImage() {
	std::println("Creating texture image");
	auto absolutePath = std::filesystem::canonical(std::filesystem::path("./resources/textures/exampleTexture.jpg"));
	auto surface = IMG_Load(absolutePath.c_str());
	if (!surface) {
		throw std::runtime_error("Failed to load texture file");
	}
	surface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
	if (!surface) {
		throw std::runtime_error("Failed to convert texture surface");
	}
	if (!SDL_LockSurface(surface)) {
		throw std::runtime_error(std::format("Failed to lock loaded image: {}", SDL_GetError()));
	}

	uint32_t width{static_cast<uint32_t>(surface->w)}, height{static_cast<uint32_t>(surface->h)};
	vk::DeviceSize imageSize = static_cast<long>(width * height) * 4;

	Buffer stagingBuffer = this->_bufferHandler.createBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc,
																													 vk::MemoryPropertyFlagBits::eHostVisible |
																															 vk::MemoryPropertyFlagBits::eHostCoherent,
																													 vma::AllocationCreateFlagBits::eHostAccessSequentialWrite);

	this->_bufferHandler.allocator.copyMemoryToAllocation(surface->pixels, stagingBuffer.allocation, 0, imageSize);

	SDL_UnlockSurface(surface);
	SDL_DestroySurface(surface);
	std::tie(this->_textureImage, this->_textureImageAllocation) =
			this->_createImage(width, height, vk::Format::eR8G8B8A8Srgb, vk::ImageTiling::eOptimal,
												 vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled);

	auto commandBuffer = this->_commandBufferHandler.beginSingleTimeCommands(this->_device);
	this->_transitionImageLayout(commandBuffer, this->_textureImage, vk::ImageLayout::eUndefined,
															 vk::ImageLayout::eTransferDstOptimal);
	vk::BufferImageCopy region{
			.bufferOffset = 0,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageSubresource = {.aspectMask = vk::ImageAspectFlagBits::eColor,
													 .mipLevel = 0,
													 .baseArrayLayer = 0,
													 .layerCount = 1},
			.imageOffset = {.x = 0, .y = 0, .z = 0},
			.imageExtent = {.width = static_cast<uint32_t>(width), .height = static_cast<uint32_t>(height), .depth = 1}};
	commandBuffer.copyBufferToImage(stagingBuffer.buffer, this->_textureImage, vk::ImageLayout::eTransferDstOptimal,
																	region);
	this->_transitionImageLayout(commandBuffer, this->_textureImage, vk::ImageLayout::eTransferDstOptimal,
															 vk::ImageLayout::eShaderReadOnlyOptimal);
	this->_commandBufferHandler.endSingleTimeCommans(this->_graphicsQueue, commandBuffer);
}

void vkEngine::_transitionImageLayout(vk::CommandBuffer &commandBuffer, const vk::Image image,
																			vk::ImageLayout oldLayout, vk::ImageLayout newLayout) {
	vk::ImageMemoryBarrier barrier{
			.oldLayout = oldLayout,
			.newLayout = newLayout,
			.srcQueueFamilyIndex = vk::QueueFamilyIgnored,
			.dstQueueFamilyIndex = vk::QueueFamilyIgnored,
			.image = image,
			.subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = 1, .layerCount = 1}};

	vk::PipelineStageFlags sourceStage, destinationStage;

	if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal) {
		barrier.srcAccessMask = {};
		barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;
		sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
		destinationStage = vk::PipelineStageFlagBits::eTransfer;
	} else if (oldLayout == vk::ImageLayout::eTransferDstOptimal &&
						 newLayout == vk::ImageLayout::eShaderReadOnlyOptimal) {
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;
		sourceStage = vk::PipelineStageFlagBits::eTransfer;
		destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
	} else {
		throw std::invalid_argument("Unsupported layout transition");
	}
	commandBuffer.pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr, barrier);
}

void vkEngine::_createTextureImageView() {
	std::println("Creating texture image view");
	this->_textureImageView = this->_createImageView(this->_textureImage, vk::Format::eR8G8B8A8Srgb);
}

void vkEngine::_createTextureSampler() {
	std::println("Creating texture sampler");
	vk::PhysicalDeviceProperties properties = this->_physicalDevice.getProperties();
	// TODO: Renderere in futuro personalizzabile
	vk::SamplerCreateInfo samplerInfo{.magFilter = vk::Filter::eLinear,
																		.minFilter = vk::Filter::eLinear,
																		.mipmapMode = vk::SamplerMipmapMode::eLinear,
																		.addressModeU = vk::SamplerAddressMode::eRepeat,
																		.addressModeV = vk::SamplerAddressMode::eRepeat,
																		.addressModeW = vk::SamplerAddressMode::eRepeat,
																		.mipLodBias = 0.f,
																		.anisotropyEnable = vk::True,
																		.maxAnisotropy = properties.limits.maxSamplerAnisotropy,
																		.compareEnable = vk::False,
																		.compareOp = vk::CompareOp::eAlways,
																		.minLod = 0.f,
																		.maxLod = 0.f,
																		.borderColor = vk::BorderColor::eIntOpaqueBlack,
																		.unnormalizedCoordinates = vk::False};
	this->_textureSampler = this->_device.createSampler(samplerInfo);
}
} // namespace vkEngine
