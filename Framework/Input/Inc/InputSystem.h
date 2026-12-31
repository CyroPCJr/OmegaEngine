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
		bool IsKeyReleased(KeyCode key) const;

		bool IsMouseDown(MouseButton button) const;
		bool IsMousePressed(MouseButton button) const;
		bool IsMouseReleased(MouseButton button) const;

		int GetMouseMoveX() const;
		int GetMouseMoveY() const;
		float GetMouseMoveZ() const; // all the turns of the wheel since the start

		// The movement since the last frame. In the relative mode it has fractions of a pixel.
		float GetMouseAxis(MouseAxis axis) const;

		int GetMouseScreenX() const;
		int GetMouseScreenY() const;

		bool IsMouseLeftEdge() const;
		bool IsMouseRightEdge() const;
		bool IsMouseTopEdge() const;
		bool IsMouseBottomEdge() const;

		void ShowSystemCursor(bool show);
		void SetMouseClipToWindow(bool clip);
		bool IsMouseClipToWindow() const;

		// Hides the cursor and keeps it in place, so the mouse can turn a camera without stopping
		// at the edges of the screen. Returns false when the system does not support it.
		bool SetMouseRelativeMode(bool relative);
		bool IsMouseRelativeMode() const;

		bool IsGamePadConnected(int player) const;

		bool IsGamePadButtonDown(int player, GamePadButton button) const;
		bool IsGamePadButtonPressed(int player, GamePadButton button) const; // only in the first frame
		bool IsGamePadButtonReleased(int player, GamePadButton button) const;
		float GetGamePadAxis(int player, GamePadAxis axis) const;

		// These are true while the button is held, like IsGamePadButtonDown()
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
			std::array<bool, static_cast<size_t>(GamePadButton::Count)> buttons{};
			std::array<float, static_cast<size_t>(GamePadAxis::Count)> axes{};
		};

		static constexpr int MaxGamePads = 4;

		void HandleEvent(const SDL_Event& event);
		void HandleMouseMove(int mouseX, int mouseY);
		void UpdateMouseMove();
		void ConnectGamePad(uint32_t deviceId);
		void DisconnectGamePad(uint32_t deviceId);
		const GamePadState& GetGamePadState(int player) const;

		std::array<SDL_Gamepad*, MaxGamePads> mGamePads{};
		std::array<GamePadState, MaxGamePads> mGamePadStates{};
		std::array<GamePadState, MaxGamePads> mPrevGamePadStates{};

		bool mCurrKeys[512]{};
		bool mPrevKeys[512]{};
		bool mPressedKeys[512]{};
		bool mReleasedKeys[512]{};

		Core::Window* mWindow = nullptr;
		Core::EventHandlerId mEventHandlerId = 0;

		float mMouseWheel = 0.0f;
		float mPrevMouseWheel = 0.0f;
		float mMouseWheelMove = 0.0f;

		int mCurrMouseX = -1;
		int mCurrMouseY = -1;
		int mPrevMouseX = -1;
		int mPrevMouseY = -1;
		int mMouseMoveX = 0;
		int mMouseMoveY = 0;

		// Relative mode
		float mPendingMouseX = 0.0f; // sum of the events since the last Update()
		float mPendingMouseY = 0.0f;
		float mRelativeMouseX = 0.0f;
		float mRelativeMouseY = 0.0f;
		float mMouseRemainderX = 0.0f; // part of the movement that does not fit in mMouseMoveX
		float mMouseRemainderY = 0.0f;
		bool mMouseRelativeMode = false;
		bool mIgnoreNextMouseMove = false;

		bool mClipMouseToWindow = false;

		bool mCurrMouseButtons[3]{};
		bool mPrevMouseButtons[3]{};
		bool mPressedMouseButtons[3]{};
		bool mReleasedMouseButtons[3]{};

		bool mMouseLeftEdge = false;
		bool mMouseRightEdge = false;
		bool mMouseTopEdge = false;
		bool mMouseBottomEdge = false;

		bool mInitialized = false;
	};

}
