#pragma once

namespace Omega::Input
{

	// The position of each key on a US keyboard, as numbered by the USB HID standard.
	// They do not follow the keyboard layout, so WASD keeps its shape on every layout.
	// SDL uses the same numbers: InputSystem.cpp checks each one.
	enum class KeyCode : uint32_t
	{
		// Keyboard roll 1
		ESCAPE = 41,
		F1 = 58,
		F2 = 59,
		F3 = 60,
		F4 = 61,
		F5 = 62,
		F6 = 63,
		F7 = 64,
		F8 = 65,
		F9 = 66,
		F10 = 67,
		F11 = 68,
		F12 = 69,

		// Keyboard roll 2
		GRAVE = 53,
		ONE = 30,
		TWO = 31,
		THREE = 32,
		FOUR = 33,
		FIVE = 34,
		SIX = 35,
		SEVEN = 36,
		EIGHT = 37,
		NINE = 38,
		ZERO = 39,
		MINUS = 45,
		EQUALS = 46,
		BACKSPACE = 42,

		// Keyboard roll 3
		TAB = 43,
		Q = 20,
		W = 26,
		E = 8,
		R = 21,
		T = 23,
		Y = 28,
		U = 24,
		I = 12,
		O = 18,
		P = 19,
		LBRACKET = 47,
		RBRACKET = 48,
		BACKSLASH = 49,

		// Keyboard roll 4
		A = 4,
		S = 22,
		D = 7,
		F = 9,
		G = 10,
		H = 11,
		J = 13,
		K = 14,
		L = 15,
		SEMICOLON = 51,
		APOSTROPHE = 52,
		ENTER = 40,

		// Keyboard roll 5
		Z = 29,
		X = 27,
		C = 6,
		V = 25,
		B = 5,
		N = 17,
		M = 16,
		COMMA = 54,
		PERIOD = 55,
		SLASH = 56,

		// Lock keys
		CAPSLOCK = 57,
		NUMLOCK = 83,
		SCROLLLOCK = 71,

		// Numpad keys
		NUMPAD1 = 89,
		NUMPAD2 = 90,
		NUMPAD3 = 91,
		NUMPAD4 = 92,
		NUMPAD5 = 93,
		NUMPAD6 = 94,
		NUMPAD7 = 95,
		NUMPAD8 = 96,
		NUMPAD9 = 97,
		NUMPAD0 = 98,
		NUM_ADD = 87,
		NUM_SUB = 86,
		NUM_MUL = 85,
		NUM_DIV = 84,
		NUM_ENTER = 88,
		NUM_DECIMAL = 99,

		// Navigation keys
		INS = 73,
		DEL = 76,
		HOME = 74,
		END = 77,
		PGUP = 75,
		PGDN = 78,

		// Support keys
		LSHIFT = 225,
		RSHIFT = 229,
		LCONTROL = 224,
		RCONTROL = 228,
		LALT = 226,
		RALT = 230,
		LWIN = 227, // Command on macOS
		RWIN = 231,
		SPACE = 44,

		// Arrow keys
		UP = 82,
		DOWN = 81,
		LEFT = 80,
		RIGHT = 79,
	};

	enum class MouseButton : uint32_t
	{
		LBUTTON = 0,
		RBUTTON = 1,
		MBUTTON = 2,
	};

	// How much the mouse moved since the last frame, not where it is
	enum class MouseAxis : uint32_t
	{
		X,
		Y, // down is positive
		Wheel,
	};

	enum class GamePadButton : uint32_t
	{
		A,
		B,
		X,
		Y,
		Back,
		Start,
		LeftShoulder,
		RightShoulder,
		LeftTrigger,
		RightTrigger,
		DPadUp,
		DPadDown,
		DPadLeft,
		DPadRight,
		LeftStick, // pressing the stick itself
		LeftStickUp,
		LeftStickDown,
		LeftStickLeft,
		LeftStickRight,
		RightStick,
		RightStickUp,
		RightStickDown,
		RightStickLeft,
		RightStickRight,
		Count,
	};

	// Sticks go from -1 to 1, with up and right as positive. Triggers go from 0 to 1.
	enum class GamePadAxis : uint32_t
	{
		LeftX,
		LeftY,
		RightX,
		RightY,
		LeftTrigger,
		RightTrigger,
		Count,
	};

}
