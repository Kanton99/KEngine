#ifndef CLEANUP_QUEUE_HPP
#define CLEANUP_QUEUE_HPP

#include <deque>
#include <functional>
#include <ranges>
namespace vkEngine {
struct CleanupQueue {
	std::deque<std::function<void()>> cleanupStack;

	void pushFunction(std::function<void()> &&function) { cleanupStack.push_back(std::move(function)); }

	void flush() {
		for (const auto &it : std::views::reverse(cleanupStack)) {
			it();
		}

		cleanupStack.clear();
	}
};
} // namespace vkEngine

#endif // !CLEANUP_QUEUE_HPP
