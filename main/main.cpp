#ifndef KENGINE_MAIN
#define KENGINE_MAIN

#include "SDL3/SDL_events.h"
#include <cstdint>
#include <exception>
#include <memory>
#define SDL_MAIN_HANDLED
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_system.h>
#include <SDL3/SDL_vulkan.h>
#include <iostream>
#include <vkEngine/engine.hpp>

constexpr int WINDOW_WIDTH{1600};
constexpr int WINDOW_HEIGHT{900};

int main() {
	try {
		// setenv("SDL_VIDEODRIVER", "x11", 1);
		std::cout << "Initializing SDL" << std::endl;
		if (!SDL_Init(SDL_INIT_VIDEO)) {
			std::cerr << "Failed to init video, Error: " << SDL_GetError() << std::endl;
			return -1;
		}
		if (!SDL_Vulkan_LoadLibrary(nullptr)) {
			std::cerr << "Failed to load vulkan library, Error: " << SDL_GetError() << std::endl;
			return -1;
		}
		std::cout << "Creating window" << std::endl;
		SDL_Window *win_raw =
				SDL_CreateWindow("test windows", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
		if (!win_raw) {
			std::cerr << "Failed to create window, Error: " << SDL_GetError() << std::endl;
			return -1;
		}
		auto window = std::shared_ptr<SDL_Window>(win_raw, [](SDL_Window *w) {
			if (w)
				SDL_DestroyWindow(w);
		});

		std::cout << "Creating engine\n";
		std::unique_ptr<vkEngine::vkEngine> engine = std::make_unique<vkEngine::vkEngine>(window);
		// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers) Test code
		engine->vertices = {{.pos = {-0.5f, -0.5f}, .color = {1.0f, 0.0f, 0.0f}, .texCoord = {1.f, 0.f}},
												{.pos = {0.5f, -0.5f}, .color = {0.0f, 1.0f, 0.0f}, .texCoord = {0.f, 0.f}},
												{.pos = {0.5f, 0.5f}, .color = {0.0f, 0.0f, 1.0f}, .texCoord = {0.f, 1.f}},
												{.pos = {-0.5f, 0.5f}, .color = {1.0f, 1.0f, 1.0f}, .texCoord = {1.f, 1.f}}};
		engine->indeces = {0, 1, 2, 2, 3, 0};
		engine->init();
		SDL_Event event;
		bool running = true;

		while (running) {
			while (SDL_PollEvent(&event)) {
				if (event.type == SDL_EVENT_QUIT)
					running = false;
				else if (event.type == SDL_EVENT_WINDOW_RESIZED) {
					int w{0}, h{0};
					SDL_GetWindowSize(win_raw, &w, &h);
					while (w == 0 || h == 0) {
						SDL_GetWindowSize(win_raw, &w, &h);
						SDL_PollEvent(&event);
					}
					engine->invalidateSwapchain();
				}
			}
			engine->updateUniformBuffer();
			engine->draw();
			SDL_Delay(static_cast<uint32_t>(1.f / 60.f) * 1000);
		}
		// NOLINTEND(cppcoreguidelines-avoid-magic-numbers)
		std::cout << "Shutting down\n";
		// engine->cleanup();

		SDL_Quit();
	} catch (const std::exception &e) {
		std::cerr << e.what() << std::endl;
	}

	return 0;
}

#endif
