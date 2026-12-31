#pragma once

#include "InputTypes.h"

namespace Omega::Input
{
	class InputSystem;

	// Anything the player can press or move
	using InputControl = std::variant<KeyCode, MouseButton, MouseAxis, GamePadButton, GamePadAxis>;

	struct InputBinding
	{
		InputControl control;
		float scale = 1.0f;

		bool operator==(const InputBinding&) const = default;
	};

	// Gives names to what the player can do, such as "Jump", and says which controls do it.
	// The game asks for the action, so the controls can change without changing the game.
	class InputActionMap final
	{
	public:
		// An action can have any number of controls. The scale only changes GetValue():
		// -1 makes a key go the other way, and 0.002 makes the mouse turn a camera slowly.
		void Bind(std::string_view action, InputControl control, float scale = 1.0f);

		// Removes the controls of the action, which continues to exist
		void ClearBindings(std::string_view action);

		bool HasAction(std::string_view action) const;
		const std::vector<InputBinding>& GetBindings(std::string_view action) const;

		// The gamepad that the actions read
		void SetPlayer(int player) noexcept { mPlayer = player; }
		int GetPlayer() const noexcept { return mPlayer; }

		// An action is down while any of its keys or buttons is down. Axes do not count.
		bool IsDown(const InputSystem& input, std::string_view action) const;
		bool IsPressed(const InputSystem& input, std::string_view action) const; // only in the first frame
		bool IsReleased(const InputSystem& input, std::string_view action) const;

		// Adds the controls of the action, each one multiplied by its scale. A key or a button that is down is 1.
		// Two controls that do the same are not faster than one. The mouse is different: its value is the
		// movement of this frame, so it has no limit and must not be multiplied by the delta time.
		float GetValue(const InputSystem& input, std::string_view action) const;

		// The key or button that the player pressed in this frame, for a screen that changes the controls
		std::optional<InputControl> FindPressedControl(const InputSystem& input) const;

		// Load() changes only the actions that are in the file. On failure it returns false and changes nothing.
		// { "Jump": [ { "key": "Space" }, { "gamePad": "A" } ], "Turn": [ { "mouseAxis": "X", "scale": 0.002 } ] }
		bool Load(const std::filesystem::path& path);
		bool Save(const std::filesystem::path& path) const;

	private:
		std::map<std::string, std::vector<InputBinding>, std::less<>> mActions;
		int mPlayer = 0;
	};
}
