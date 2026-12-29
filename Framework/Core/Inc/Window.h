#pragma once

#include "EventHandler.h"

struct SDL_Window;
union SDL_Event;

namespace Omega::Core
{
	class Window final
	{
	public:
		using EventSignal = Event<const SDL_Event&>;

		Window() noexcept = default;
		~Window();
		// copy ctor
		Window(const Window&) = delete;
		// copy assignment
		Window& operator=(const Window&) = delete;
		// move ctor
		Window(Window&&) = delete;
		// move assignment
		Window& operator=(Window&&) = delete;

		// Returns false, and logs the reason, when the window cannot be created.
		bool Initialize(const std::string& appName, uint32_t width, uint32_t height);
		void Terminate() noexcept;

		// Handles the pending events and forwards each one to the handlers in GetEvents().
		void ProcessMessage();

		// The events also cover the keyboard, the mouse and the gamepads.
		EventSignal& GetEvents() noexcept { return mEvents; }

		SDL_Window* GetWindow() const noexcept { return mWindow; }
		bool IsActive() const noexcept { return mActive; }
	private:
		EventSignal mEvents;
		SDL_Window* mWindow = nullptr;
		bool mActive = false;
	};
}
