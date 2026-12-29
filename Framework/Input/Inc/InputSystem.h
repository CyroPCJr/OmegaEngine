#pragma once

#include "InputTypes.h"

struct SDL_Gamepad;
union SDL_Event;

namespace Omega::Core { class Window; }

namespace Omega::Input {

	class InputSystem
	{
	public:
		static void StaticInitialize(Core::Window& window);
		static void StaticTerminate();
		static std::optional <std::reference_wrapper<InputSystem>> Get();

	public:
		InputSystem() = default;
		~InputSystem();

		InputSystem(const InputSystem&) = delete;
		InputSystem& operator=(const InputSystem&) = delete;

		void Initialize(Core::Window& window);
		void Terminate();

		void Update();

		bool IsKeyDown(KeyCode key) const;
		bool IsKeyPressed(KeyCode key) const;

		bool IsMouseDown(MouseButton button) const;
		bool IsMousePressed(MouseButton button) const;

		int GetMouseMoveX() const;
		int GetMouseMoveY() const;
		float GetMouseMoveZ() const;

		int GetMouseScreenX() const;
		int GetMouseScreenY() const;

		bool IsMouseLeftEdge() const;
		bool IsMouseRightEdge() const;
		bool IsMouseTopEdge() const;
		bool IsMouseBottomEdge() const;

		void ShowSystemCursor(bool show);
		void SetMouseClipToWindow(bool clip);
		bool IsMouseClipToWindow() const;

		bool IsGamePadConnected(int player) const;

		bool IsAPressed(int player) const;
		bool IsBPressed(int player) const;
		bool IsXPressed(int player) const;
		bool IsYPressed(int player) const;

		bool IsLeftShoulderPressed(int player) const;
		bool IsLeftTriggerPressed(int player) const;
		bool IsRightShoulderPressed(int player) const;
		bool IsRightTriggerPressed(int player) const;

		bool IsDPadUp(int player) const;
		bool IsDPadDown(int player) const;
		bool IsDPadLeft(int player) const;
		bool IsDPadRight(int player) const;

		bool IsLeftThumbStickUp(int player) const;
		bool IsLeftThumbStickDown(int player) const;
		bool IsLeftThumbStickLeft(int player) const;
		bool IsLeftThumbStickRight(int player) const;

		bool IsRightThumbStickUp(int player) const;
		bool IsRightThumbStickDown(int player) const;
		bool IsRightThumbStickLeft(int player) const;
		bool IsRightThumbStickRight(int player) const;

		float GetLeftAnalogX(int player) const;
		float GetLeftAnalogY(int player) const;
		float GetRightAnalogX(int player) const;
		float GetRightAnalogY(int player) const;

	private:
		// Copy of a gamepad at the last Update(). All zero when it is not connected.
		struct GamePadState
		{
			bool connected = false;
			bool a = false;
			bool b = false;
			bool x = false;
			bool y = false;
			bool leftShoulder = false;
			bool rightShoulder = false;
			bool dPadUp = false;
			bool dPadDown = false;
			bool dPadLeft = false;
			bool dPadRight = false;
			float leftTrigger = 0.0f;
			float rightTrigger = 0.0f;
			float leftX = 0.0f;
			float leftY = 0.0f; // up is positive
			float rightX = 0.0f;
			float rightY = 0.0f; // up is positive
		};

		static constexpr int MaxGamePads = 4;

		void HandleEvent(const SDL_Event& event);
		void HandleMouseMove(int mouseX, int mouseY);
		void ConnectGamePad(uint32_t deviceId);
		void DisconnectGamePad(uint32_t deviceId);
		const GamePadState& GetGamePadState(int player) const;

		std::array<SDL_Gamepad*, MaxGamePads> mGamePads{};
		std::array<GamePadState, MaxGamePads> mGamePadStates{};

		bool mCurrKeys[512]{};
		bool mPrevKeys[512]{};
		bool mPressedKeys[512]{};

		Core::Window* mWindow = nullptr;
		Core::EventHandlerId mEventHandlerId = 0;

		float mMouseWheel = 0.0f;

		int mCurrMouseX = -1;
		int mCurrMouseY = -1;
		int mPrevMouseX = -1;
		int mPrevMouseY = -1;
		int mMouseMoveX = 0;
		int mMouseMoveY = 0;

		bool mClipMouseToWindow = false;

		bool mCurrMouseButtons[3]{};
		bool mPrevMouseButtons[3]{};
		bool mPressedMouseButtons[3]{};

		bool mMouseLeftEdge = false;
		bool mMouseRightEdge = false;
		bool mMouseTopEdge = false;
		bool mMouseBottomEdge = false;

		bool mInitialized = false;
	};

}
