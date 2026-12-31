#include "Precompiled.h"
#include "InputSystem.h"

#include <cmath>

#include <SDL3/SDL.h>

using namespace Omega;
using namespace Omega::Input;

namespace
{
	// The dead zones that the XInput documentation recommends
	constexpr float LEFT_STICK_DEAD_ZONE = 7849.0f / 32767.0f;
	constexpr float RIGHT_STICK_DEAD_ZONE = 8689.0f / 32767.0f;
	constexpr float TRIGGER_DEAD_ZONE = 30.0f / 255.0f;
	constexpr float PRESSED_THRESHOLD = 0.5f;

	std::unique_ptr<InputSystem> sInputSystem;

	// Returns the axis from -1 to 1, starting from zero at the edge of the dead zone
	float ReadAxis(SDL_Gamepad* gamePad, SDL_GamepadAxis axis, float deadZone)
	{
		const float value = static_cast<float>(SDL_GetGamepadAxis(gamePad, axis)) / 32767.0f;
		const float magnitude = std::abs(value);
		if (magnitude <= deadZone)
		{
			return 0.0f;
		}
		return std::copysign(std::min((magnitude - deadZone) / (1.0f - deadZone), 1.0f), value);
	}

	constexpr size_t ToIndex(GamePadButton button)
	{
		return static_cast<size_t>(button);
	}

	constexpr size_t ToIndex(GamePadAxis axis)
	{
		return static_cast<size_t>(axis);
	}

	// Returns the whole pixels of the movement, and keeps the rest for the next frame
	int TakeWholePixels(float movement, float& remainder)
	{
		remainder += movement;
		const float whole = std::trunc(remainder);
		remainder -= whole;
		return static_cast<int>(whole);
	}

	// KeyCode is used as an SDL scancode without a conversion table
	static_assert(static_cast<int>(KeyCode::ESCAPE) == SDL_SCANCODE_ESCAPE);
	static_assert(static_cast<int>(KeyCode::F1) == SDL_SCANCODE_F1);
	static_assert(static_cast<int>(KeyCode::F2) == SDL_SCANCODE_F2);
	static_assert(static_cast<int>(KeyCode::F3) == SDL_SCANCODE_F3);
	static_assert(static_cast<int>(KeyCode::F4) == SDL_SCANCODE_F4);
	static_assert(static_cast<int>(KeyCode::F5) == SDL_SCANCODE_F5);
	static_assert(static_cast<int>(KeyCode::F6) == SDL_SCANCODE_F6);
	static_assert(static_cast<int>(KeyCode::F7) == SDL_SCANCODE_F7);
	static_assert(static_cast<int>(KeyCode::F8) == SDL_SCANCODE_F8);
	static_assert(static_cast<int>(KeyCode::F9) == SDL_SCANCODE_F9);
	static_assert(static_cast<int>(KeyCode::F10) == SDL_SCANCODE_F10);
	static_assert(static_cast<int>(KeyCode::F11) == SDL_SCANCODE_F11);
	static_assert(static_cast<int>(KeyCode::F12) == SDL_SCANCODE_F12);
	static_assert(static_cast<int>(KeyCode::GRAVE) == SDL_SCANCODE_GRAVE);
	static_assert(static_cast<int>(KeyCode::ONE) == SDL_SCANCODE_1);
	static_assert(static_cast<int>(KeyCode::TWO) == SDL_SCANCODE_2);
	static_assert(static_cast<int>(KeyCode::THREE) == SDL_SCANCODE_3);
	static_assert(static_cast<int>(KeyCode::FOUR) == SDL_SCANCODE_4);
	static_assert(static_cast<int>(KeyCode::FIVE) == SDL_SCANCODE_5);
	static_assert(static_cast<int>(KeyCode::SIX) == SDL_SCANCODE_6);
	static_assert(static_cast<int>(KeyCode::SEVEN) == SDL_SCANCODE_7);
	static_assert(static_cast<int>(KeyCode::EIGHT) == SDL_SCANCODE_8);
	static_assert(static_cast<int>(KeyCode::NINE) == SDL_SCANCODE_9);
	static_assert(static_cast<int>(KeyCode::ZERO) == SDL_SCANCODE_0);
	static_assert(static_cast<int>(KeyCode::MINUS) == SDL_SCANCODE_MINUS);
	static_assert(static_cast<int>(KeyCode::EQUALS) == SDL_SCANCODE_EQUALS);
	static_assert(static_cast<int>(KeyCode::BACKSPACE) == SDL_SCANCODE_BACKSPACE);
	static_assert(static_cast<int>(KeyCode::TAB) == SDL_SCANCODE_TAB);
	static_assert(static_cast<int>(KeyCode::Q) == SDL_SCANCODE_Q);
	static_assert(static_cast<int>(KeyCode::W) == SDL_SCANCODE_W);
	static_assert(static_cast<int>(KeyCode::E) == SDL_SCANCODE_E);
	static_assert(static_cast<int>(KeyCode::R) == SDL_SCANCODE_R);
	static_assert(static_cast<int>(KeyCode::T) == SDL_SCANCODE_T);
	static_assert(static_cast<int>(KeyCode::Y) == SDL_SCANCODE_Y);
	static_assert(static_cast<int>(KeyCode::U) == SDL_SCANCODE_U);
	static_assert(static_cast<int>(KeyCode::I) == SDL_SCANCODE_I);
	static_assert(static_cast<int>(KeyCode::O) == SDL_SCANCODE_O);
	static_assert(static_cast<int>(KeyCode::P) == SDL_SCANCODE_P);
	static_assert(static_cast<int>(KeyCode::LBRACKET) == SDL_SCANCODE_LEFTBRACKET);
	static_assert(static_cast<int>(KeyCode::RBRACKET) == SDL_SCANCODE_RIGHTBRACKET);
	static_assert(static_cast<int>(KeyCode::BACKSLASH) == SDL_SCANCODE_BACKSLASH);
	static_assert(static_cast<int>(KeyCode::A) == SDL_SCANCODE_A);
	static_assert(static_cast<int>(KeyCode::S) == SDL_SCANCODE_S);
	static_assert(static_cast<int>(KeyCode::D) == SDL_SCANCODE_D);
	static_assert(static_cast<int>(KeyCode::F) == SDL_SCANCODE_F);
	static_assert(static_cast<int>(KeyCode::G) == SDL_SCANCODE_G);
	static_assert(static_cast<int>(KeyCode::H) == SDL_SCANCODE_H);
	static_assert(static_cast<int>(KeyCode::J) == SDL_SCANCODE_J);
	static_assert(static_cast<int>(KeyCode::K) == SDL_SCANCODE_K);
	static_assert(static_cast<int>(KeyCode::L) == SDL_SCANCODE_L);
	static_assert(static_cast<int>(KeyCode::SEMICOLON) == SDL_SCANCODE_SEMICOLON);
	static_assert(static_cast<int>(KeyCode::APOSTROPHE) == SDL_SCANCODE_APOSTROPHE);
	static_assert(static_cast<int>(KeyCode::ENTER) == SDL_SCANCODE_RETURN);
	static_assert(static_cast<int>(KeyCode::Z) == SDL_SCANCODE_Z);
	static_assert(static_cast<int>(KeyCode::X) == SDL_SCANCODE_X);
	static_assert(static_cast<int>(KeyCode::C) == SDL_SCANCODE_C);
	static_assert(static_cast<int>(KeyCode::V) == SDL_SCANCODE_V);
	static_assert(static_cast<int>(KeyCode::B) == SDL_SCANCODE_B);
	static_assert(static_cast<int>(KeyCode::N) == SDL_SCANCODE_N);
	static_assert(static_cast<int>(KeyCode::M) == SDL_SCANCODE_M);
	static_assert(static_cast<int>(KeyCode::COMMA) == SDL_SCANCODE_COMMA);
	static_assert(static_cast<int>(KeyCode::PERIOD) == SDL_SCANCODE_PERIOD);
	static_assert(static_cast<int>(KeyCode::SLASH) == SDL_SCANCODE_SLASH);
	static_assert(static_cast<int>(KeyCode::CAPSLOCK) == SDL_SCANCODE_CAPSLOCK);
	static_assert(static_cast<int>(KeyCode::NUMLOCK) == SDL_SCANCODE_NUMLOCKCLEAR);
	static_assert(static_cast<int>(KeyCode::SCROLLLOCK) == SDL_SCANCODE_SCROLLLOCK);
	static_assert(static_cast<int>(KeyCode::NUMPAD1) == SDL_SCANCODE_KP_1);
	static_assert(static_cast<int>(KeyCode::NUMPAD2) == SDL_SCANCODE_KP_2);
	static_assert(static_cast<int>(KeyCode::NUMPAD3) == SDL_SCANCODE_KP_3);
	static_assert(static_cast<int>(KeyCode::NUMPAD4) == SDL_SCANCODE_KP_4);
	static_assert(static_cast<int>(KeyCode::NUMPAD5) == SDL_SCANCODE_KP_5);
	static_assert(static_cast<int>(KeyCode::NUMPAD6) == SDL_SCANCODE_KP_6);
	static_assert(static_cast<int>(KeyCode::NUMPAD7) == SDL_SCANCODE_KP_7);
	static_assert(static_cast<int>(KeyCode::NUMPAD8) == SDL_SCANCODE_KP_8);
	static_assert(static_cast<int>(KeyCode::NUMPAD9) == SDL_SCANCODE_KP_9);
	static_assert(static_cast<int>(KeyCode::NUMPAD0) == SDL_SCANCODE_KP_0);
	static_assert(static_cast<int>(KeyCode::NUM_ADD) == SDL_SCANCODE_KP_PLUS);
	static_assert(static_cast<int>(KeyCode::NUM_SUB) == SDL_SCANCODE_KP_MINUS);
	static_assert(static_cast<int>(KeyCode::NUM_MUL) == SDL_SCANCODE_KP_MULTIPLY);
	static_assert(static_cast<int>(KeyCode::NUM_DIV) == SDL_SCANCODE_KP_DIVIDE);
	static_assert(static_cast<int>(KeyCode::NUM_ENTER) == SDL_SCANCODE_KP_ENTER);
	static_assert(static_cast<int>(KeyCode::NUM_DECIMAL) == SDL_SCANCODE_KP_PERIOD);
	static_assert(static_cast<int>(KeyCode::INS) == SDL_SCANCODE_INSERT);
	static_assert(static_cast<int>(KeyCode::DEL) == SDL_SCANCODE_DELETE);
	static_assert(static_cast<int>(KeyCode::HOME) == SDL_SCANCODE_HOME);
	static_assert(static_cast<int>(KeyCode::END) == SDL_SCANCODE_END);
	static_assert(static_cast<int>(KeyCode::PGUP) == SDL_SCANCODE_PAGEUP);
	static_assert(static_cast<int>(KeyCode::PGDN) == SDL_SCANCODE_PAGEDOWN);
	static_assert(static_cast<int>(KeyCode::LSHIFT) == SDL_SCANCODE_LSHIFT);
	static_assert(static_cast<int>(KeyCode::RSHIFT) == SDL_SCANCODE_RSHIFT);
	static_assert(static_cast<int>(KeyCode::LCONTROL) == SDL_SCANCODE_LCTRL);
	static_assert(static_cast<int>(KeyCode::RCONTROL) == SDL_SCANCODE_RCTRL);
	static_assert(static_cast<int>(KeyCode::LALT) == SDL_SCANCODE_LALT);
	static_assert(static_cast<int>(KeyCode::RALT) == SDL_SCANCODE_RALT);
	static_assert(static_cast<int>(KeyCode::LWIN) == SDL_SCANCODE_LGUI);
	static_assert(static_cast<int>(KeyCode::RWIN) == SDL_SCANCODE_RGUI);
	static_assert(static_cast<int>(KeyCode::SPACE) == SDL_SCANCODE_SPACE);
	static_assert(static_cast<int>(KeyCode::UP) == SDL_SCANCODE_UP);
	static_assert(static_cast<int>(KeyCode::DOWN) == SDL_SCANCODE_DOWN);
	static_assert(static_cast<int>(KeyCode::LEFT) == SDL_SCANCODE_LEFT);
	static_assert(static_cast<int>(KeyCode::RIGHT) == SDL_SCANCODE_RIGHT);
}

void InputSystem::StaticInitialize(Core::Window& window)
{
	OMEGAASSERT(sInputSystem == nullptr, "[InputSystem] System already initialized!");
	sInputSystem = std::make_unique<InputSystem>();
	sInputSystem->Initialize(window);
}

void InputSystem::StaticTerminate()
{
	if (sInputSystem != nullptr)
	{
		sInputSystem->Terminate();
		sInputSystem.reset();
	}
}

std::optional <std::reference_wrapper<InputSystem>> InputSystem::Get()
{
	OMEGAASSERT(sInputSystem != nullptr, "[InputSystem] No system registered.");
	if (sInputSystem) 
	{
		return std::reference_wrapper<InputSystem>(*sInputSystem);
	}
	return std::nullopt;
}

InputSystem::~InputSystem()
{
	OMEGAASSERT(!mInitialized, "[InputSystem] Terminate() must be called to clean up!");
}

void InputSystem::Initialize(Core::Window& window)
{
	// Check if we have already initialized the system
	if (mInitialized)
	{
		LOG("[InputSystem] System already initialized.");
		return;
	}

	LOG("[InputSystem] Initializing...");

	// The keyboard and the mouse still work without gamepads
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
	{
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "[InputSystem] Gamepads are not available: %s", SDL_GetError());
	}

	mWindow = &window;
	mEventHandlerId = window.GetEvents().Add([this](const SDL_Event& event) { HandleEvent(event); });
	mInitialized = true;

	LOG("[InputSystem] System initialized.");
}

void InputSystem::Terminate()
{
	// Check if we have already terminated the system
	if (!mInitialized)
	{
		LOG("[InputSystem] System already terminated.");
		return;
	}

	LOG("[InputSystem] Terminating...");

	if (mMouseRelativeMode)
	{
		SetMouseRelativeMode(false);
	}
	mWindow->GetEvents().Remove(mEventHandlerId);
	mWindow = nullptr;

	for (auto& gamePad : mGamePads)
	{
		SDL_CloseGamepad(std::exchange(gamePad, nullptr));
	}
	mGamePadStates = {};
	mPrevGamePadStates = {};
	SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
	mInitialized = false;

	LOG("[InputSystem] System terminated.");
}

void InputSystem::Update()
{
	OMEGAASSERT(mInitialized, "[InputSystem] System not initialized.");

	// Store the previous keyboard state
	for (int i = 0; i < 512; ++i)
	{
		mPressedKeys[i] = !mPrevKeys[i] && mCurrKeys[i];
		mReleasedKeys[i] = mPrevKeys[i] && !mCurrKeys[i];
	}
	memcpy(mPrevKeys, mCurrKeys, sizeof(mCurrKeys));

	// Update mouse movement
	UpdateMouseMove();

	// Store the previous mouse state
	for (int i = 0; i < 3; ++i)
	{
		mPressedMouseButtons[i] = !mPrevMouseButtons[i] && mCurrMouseButtons[i];
		mReleasedMouseButtons[i] = mPrevMouseButtons[i] && !mCurrMouseButtons[i];
	}
	memcpy(mPrevMouseButtons, mCurrMouseButtons, sizeof(mCurrMouseButtons));

	// Update game pad
	mPrevGamePadStates = mGamePadStates;
	for (size_t i = 0; i < mGamePads.size(); ++i)
	{
		auto& state = mGamePadStates[i];
		state = {};

		SDL_Gamepad* gamePad = mGamePads[i];
		if (gamePad == nullptr)
		{
			continue;
		}

		state.connected = true;
		const auto readButton = [&state, gamePad](GamePadButton button, SDL_GamepadButton source)
		{
			state.buttons[ToIndex(button)] = SDL_GetGamepadButton(gamePad, source);
		};
		readButton(GamePadButton::A, SDL_GAMEPAD_BUTTON_SOUTH);
		readButton(GamePadButton::B, SDL_GAMEPAD_BUTTON_EAST);
		readButton(GamePadButton::X, SDL_GAMEPAD_BUTTON_WEST);
		readButton(GamePadButton::Y, SDL_GAMEPAD_BUTTON_NORTH);
		readButton(GamePadButton::Back, SDL_GAMEPAD_BUTTON_BACK);
		readButton(GamePadButton::Start, SDL_GAMEPAD_BUTTON_START);
		readButton(GamePadButton::LeftShoulder, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
		readButton(GamePadButton::RightShoulder, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
		readButton(GamePadButton::DPadUp, SDL_GAMEPAD_BUTTON_DPAD_UP);
		readButton(GamePadButton::DPadDown, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
		readButton(GamePadButton::DPadLeft, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
		readButton(GamePadButton::DPadRight, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
		readButton(GamePadButton::LeftStick, SDL_GAMEPAD_BUTTON_LEFT_STICK);
		readButton(GamePadButton::RightStick, SDL_GAMEPAD_BUTTON_RIGHT_STICK);

		auto& axes = state.axes;
		axes[ToIndex(GamePadAxis::LeftX)] = ReadAxis(gamePad, SDL_GAMEPAD_AXIS_LEFTX, LEFT_STICK_DEAD_ZONE);
		axes[ToIndex(GamePadAxis::LeftY)] = -ReadAxis(gamePad, SDL_GAMEPAD_AXIS_LEFTY, LEFT_STICK_DEAD_ZONE); // down is positive in SDL
		axes[ToIndex(GamePadAxis::RightX)] = ReadAxis(gamePad, SDL_GAMEPAD_AXIS_RIGHTX, RIGHT_STICK_DEAD_ZONE);
		axes[ToIndex(GamePadAxis::RightY)] = -ReadAxis(gamePad, SDL_GAMEPAD_AXIS_RIGHTY, RIGHT_STICK_DEAD_ZONE);
		axes[ToIndex(GamePadAxis::LeftTrigger)] = ReadAxis(gamePad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, TRIGGER_DEAD_ZONE);
		axes[ToIndex(GamePadAxis::RightTrigger)] = ReadAxis(gamePad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, TRIGGER_DEAD_ZONE);

		// The triggers and the directions of the sticks also work as buttons
		const auto readAxisAsButton = [&state](GamePadButton button, GamePadAxis axis, float direction)
		{
			state.buttons[ToIndex(button)] = state.axes[ToIndex(axis)] * direction > PRESSED_THRESHOLD;
		};
		readAxisAsButton(GamePadButton::LeftTrigger, GamePadAxis::LeftTrigger, 1.0f);
		readAxisAsButton(GamePadButton::RightTrigger, GamePadAxis::RightTrigger, 1.0f);
		readAxisAsButton(GamePadButton::LeftStickUp, GamePadAxis::LeftY, 1.0f);
		readAxisAsButton(GamePadButton::LeftStickDown, GamePadAxis::LeftY, -1.0f);
		readAxisAsButton(GamePadButton::LeftStickLeft, GamePadAxis::LeftX, -1.0f);
		readAxisAsButton(GamePadButton::LeftStickRight, GamePadAxis::LeftX, 1.0f);
		readAxisAsButton(GamePadButton::RightStickUp, GamePadAxis::RightY, 1.0f);
		readAxisAsButton(GamePadButton::RightStickDown, GamePadAxis::RightY, -1.0f);
		readAxisAsButton(GamePadButton::RightStickLeft, GamePadAxis::RightX, -1.0f);
		readAxisAsButton(GamePadButton::RightStickRight, GamePadAxis::RightX, 1.0f);
	}
}

void InputSystem::HandleEvent(const SDL_Event& event)
{
	switch (event.type)
	{
	case SDL_EVENT_KEY_DOWN:
	case SDL_EVENT_KEY_UP:
	{
		if (static_cast<size_t>(event.key.scancode) < std::size(mCurrKeys))
		{
			mCurrKeys[event.key.scancode] = event.key.down;
		}
		break;
	}
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	case SDL_EVENT_MOUSE_BUTTON_UP:
	{
		if (event.button.button == SDL_BUTTON_LEFT)
		{
			mCurrMouseButtons[static_cast<int>(MouseButton::LBUTTON)] = event.button.down;
		}
		else if (event.button.button == SDL_BUTTON_RIGHT)
		{
			mCurrMouseButtons[static_cast<int>(MouseButton::RBUTTON)] = event.button.down;
		}
		else if (event.button.button == SDL_BUTTON_MIDDLE)
		{
			mCurrMouseButtons[static_cast<int>(MouseButton::MBUTTON)] = event.button.down;
		}
		break;
	}
	case SDL_EVENT_MOUSE_WHEEL:
	{
		mMouseWheel += event.wheel.y;
		break;
	}
	case SDL_EVENT_MOUSE_MOTION:
	{
		if (mMouseRelativeMode)
		{
			// The cursor does not move, so only the relative movement matters
			mPendingMouseX += event.motion.xrel;
			mPendingMouseY += event.motion.yrel;
		}
		else
		{
			HandleMouseMove(static_cast<int>(event.motion.x), static_cast<int>(event.motion.y));
		}
		break;
	}
	case SDL_EVENT_WINDOW_FOCUS_LOST:
	{
		mMouseLeftEdge = false;
		mMouseRightEdge = false;
		mMouseTopEdge = false;
		mMouseBottomEdge = false;
		break;
	}
	case SDL_EVENT_GAMEPAD_ADDED:
	{
		ConnectGamePad(event.gdevice.which);
		break;
	}
	case SDL_EVENT_GAMEPAD_REMOVED:
	{
		DisconnectGamePad(event.gdevice.which);
		break;
	}
	default:
		break;
	}
}

void InputSystem::HandleMouseMove(int mouseX, int mouseY)
{
	mCurrMouseX = mouseX;
	mCurrMouseY = mouseY;
	if (mPrevMouseX == -1 || mIgnoreNextMouseMove)
	{
		mIgnoreNextMouseMove = false;
		mPrevMouseX = mouseX;
		mPrevMouseY = mouseY;
	}

	int width = 0;
	int height = 0;
	SDL_GetWindowSize(mWindow->GetWindow(), &width, &height);
	mMouseLeftEdge = mouseX <= 0;
	mMouseRightEdge = mouseX + 1 >= width;
	mMouseTopEdge = mouseY <= 0;
	mMouseBottomEdge = mouseY + 1 >= height;
}

void InputSystem::UpdateMouseMove()
{
	if (mMouseRelativeMode)
	{
		mRelativeMouseX = std::exchange(mPendingMouseX, 0.0f);
		mRelativeMouseY = std::exchange(mPendingMouseY, 0.0f);
		mMouseMoveX = TakeWholePixels(mRelativeMouseX, mMouseRemainderX);
		mMouseMoveY = TakeWholePixels(mRelativeMouseY, mMouseRemainderY);
	}
	else
	{
		mMouseMoveX = mCurrMouseX - mPrevMouseX;
		mMouseMoveY = mCurrMouseY - mPrevMouseY;
		mPrevMouseX = mCurrMouseX;
		mPrevMouseY = mCurrMouseY;
	}

	mMouseWheelMove = mMouseWheel - mPrevMouseWheel;
	mPrevMouseWheel = mMouseWheel;
}

void InputSystem::ConnectGamePad(uint32_t deviceId)
{
	if (SDL_GetGamepadFromID(deviceId) != nullptr)
	{
		return; // already open
	}

	const auto freeSlot = std::ranges::find(mGamePads, nullptr);
	if (freeSlot == mGamePads.end())
	{
		return;
	}

	*freeSlot = SDL_OpenGamepad(deviceId);
	if (*freeSlot == nullptr)
	{
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "[InputSystem] Failed to open a gamepad: %s", SDL_GetError());
	}
}

void InputSystem::DisconnectGamePad(uint32_t deviceId)
{
	for (auto& gamePad : mGamePads)
	{
		if (gamePad != nullptr && SDL_GetGamepadID(gamePad) == deviceId)
		{
			SDL_CloseGamepad(std::exchange(gamePad, nullptr));
		}
	}
}

const InputSystem::GamePadState& InputSystem::GetGamePadState(int player) const
{
	OMEGAASSERT(player >= 0 && player < MaxGamePads, "[InputSystem] Invalid player: %d", player);
	return mGamePadStates[player];
}

bool InputSystem::IsKeyDown(KeyCode key) const
{
	return mCurrKeys[(int)key];
}

bool InputSystem::IsKeyPressed(KeyCode key) const
{
	return mPressedKeys[(int)key];
}

bool InputSystem::IsKeyReleased(KeyCode key) const
{
	return mReleasedKeys[(int)key];
}

bool InputSystem::IsMouseDown(MouseButton button) const
{
	return mCurrMouseButtons[(int)button];
}

bool InputSystem::IsMousePressed(MouseButton button) const
{
	return mPressedMouseButtons[(int)button];
}

bool InputSystem::IsMouseReleased(MouseButton button) const
{
	return mReleasedMouseButtons[(int)button];
}

int InputSystem::GetMouseMoveX() const
{
	return mMouseMoveX;
}

int InputSystem::GetMouseMoveY() const
{
	return mMouseMoveY;
}

float InputSystem::GetMouseMoveZ() const
{
	return mMouseWheel;
}

float InputSystem::GetMouseAxis(MouseAxis axis) const
{
	switch (axis)
	{
	case MouseAxis::X: return mMouseRelativeMode ? mRelativeMouseX : static_cast<float>(mMouseMoveX);
	case MouseAxis::Y: return mMouseRelativeMode ? mRelativeMouseY : static_cast<float>(mMouseMoveY);
	case MouseAxis::Wheel: return mMouseWheelMove;
	}
	return 0.0f;
}

int InputSystem::GetMouseScreenX() const
{
	return mCurrMouseX;
}

int InputSystem::GetMouseScreenY() const
{
	return mCurrMouseY;
}

bool InputSystem::IsMouseLeftEdge() const
{
	return mMouseLeftEdge;
}

bool InputSystem::IsMouseRightEdge() const
{
	return mMouseRightEdge;
}

bool InputSystem::IsMouseTopEdge() const
{
	return mMouseTopEdge;
}

bool InputSystem::IsMouseBottomEdge() const
{
	return mMouseBottomEdge;
}

void InputSystem::ShowSystemCursor(bool show)
{
	if (show)
	{
		SDL_ShowCursor();
	}
	else
	{
		SDL_HideCursor();
	}
}

void InputSystem::SetMouseClipToWindow(bool clip)
{
	mClipMouseToWindow = clip;
	SDL_SetWindowMouseGrab(mWindow->GetWindow(), clip);
}

bool InputSystem::IsMouseClipToWindow() const
{
	return mClipMouseToWindow;
}

bool InputSystem::SetMouseRelativeMode(bool relative)
{
	if (relative == mMouseRelativeMode)
	{
		return true;
	}
	if (!relative && mCurrMouseX != -1)
	{
		// In the relative mode this only tells SDL where to put the cursor when it leaves the mode
		SDL_WarpMouseInWindow(mWindow->GetWindow(), static_cast<float>(mCurrMouseX), static_cast<float>(mCurrMouseY));
	}
	if (!SDL_SetWindowRelativeMouseMode(mWindow->GetWindow(), relative))
	{
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "[InputSystem] Failed to change the relative mode of the mouse: %s", SDL_GetError());
		return false;
	}

	mMouseRelativeMode = relative;
	mPendingMouseX = 0.0f;
	mPendingMouseY = 0.0f;
	mRelativeMouseX = 0.0f;
	mRelativeMouseY = 0.0f;
	mMouseRemainderX = 0.0f;
	mMouseRemainderY = 0.0f;
	mMouseMoveX = 0;
	mMouseMoveY = 0;
	mMouseLeftEdge = false;
	mMouseRightEdge = false;
	mMouseTopEdge = false;
	mMouseBottomEdge = false;

	// The cursor can come back in another place, and that is not a movement of the player
	mPrevMouseX = mCurrMouseX;
	mPrevMouseY = mCurrMouseY;
	mIgnoreNextMouseMove = !relative;
	return true;
}

bool InputSystem::IsMouseRelativeMode() const
{
	return mMouseRelativeMode;
}

bool InputSystem::IsGamePadConnected(int player) const
{
	return GetGamePadState(player).connected;
}

bool InputSystem::IsGamePadButtonDown(int player, GamePadButton button) const
{
	return GetGamePadState(player).buttons[ToIndex(button)];
}

bool InputSystem::IsGamePadButtonPressed(int player, GamePadButton button) const
{
	return IsGamePadButtonDown(player, button) && !mPrevGamePadStates[player].buttons[ToIndex(button)];
}

bool InputSystem::IsGamePadButtonReleased(int player, GamePadButton button) const
{
	return !IsGamePadButtonDown(player, button) && mPrevGamePadStates[player].buttons[ToIndex(button)];
}

float InputSystem::GetGamePadAxis(int player, GamePadAxis axis) const
{
	return GetGamePadState(player).axes[ToIndex(axis)];
}

bool InputSystem::IsAPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::A);
}

bool InputSystem::IsBPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::B);
}

bool InputSystem::IsXPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::X);
}

bool InputSystem::IsYPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::Y);
}

bool InputSystem::IsLeftShoulderPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::LeftShoulder);
}

bool InputSystem::IsLeftTriggerPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::LeftTrigger);
}

bool InputSystem::IsRightShoulderPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::RightShoulder);
}

bool InputSystem::IsRightTriggerPressed(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::RightTrigger);
}

bool InputSystem::IsDPadUp(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::DPadUp);
}

bool InputSystem::IsDPadDown(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::DPadDown);
}

bool InputSystem::IsDPadLeft(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::DPadLeft);
}

bool InputSystem::IsDPadRight(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::DPadRight);
}

bool InputSystem::IsLeftThumbStickUp(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::LeftStickUp);
}

bool InputSystem::IsLeftThumbStickDown(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::LeftStickDown);
}

bool InputSystem::IsLeftThumbStickLeft(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::LeftStickLeft);
}

bool InputSystem::IsLeftThumbStickRight(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::LeftStickRight);
}

bool InputSystem::IsRightThumbStickUp(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::RightStickUp);
}

bool InputSystem::IsRightThumbStickDown(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::RightStickDown);
}

bool InputSystem::IsRightThumbStickLeft(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::RightStickLeft);
}

bool InputSystem::IsRightThumbStickRight(int player) const
{
	return IsGamePadButtonDown(player, GamePadButton::RightStickRight);
}

float InputSystem::GetLeftAnalogX(int player) const
{
	return GetGamePadAxis(player, GamePadAxis::LeftX);
}

float InputSystem::GetLeftAnalogY(int player) const
{
	return GetGamePadAxis(player, GamePadAxis::LeftY);
}

float InputSystem::GetRightAnalogX(int player) const
{
	return GetGamePadAxis(player, GamePadAxis::RightX);
}

float InputSystem::GetRightAnalogY(int player) const
{
	return GetGamePadAxis(player, GamePadAxis::RightY);
}
