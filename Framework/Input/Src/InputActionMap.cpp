#include "Precompiled.h"
#include "InputActionMap.h"
#include "InputSystem.h"

#include <cmath>
#include <fstream>
#include <iterator>
#include <type_traits>

#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>
#include <SDL3/SDL_keyboard.h>

using namespace Omega::Input;

namespace
{
	constexpr uint32_t KEY_COUNT = SDL_SCANCODE_COUNT;

	// In the order of the enums
	constexpr std::array<const char*, 3> MOUSE_BUTTON_NAMES{ "Left", "Right", "Middle" };
	constexpr std::array<const char*, 3> MOUSE_AXIS_NAMES{ "X", "Y", "Wheel" };
	constexpr std::array GAME_PAD_BUTTON_NAMES
	{
		"A", "B", "X", "Y", "Back", "Start",
		"LeftShoulder", "RightShoulder", "LeftTrigger", "RightTrigger",
		"DPadUp", "DPadDown", "DPadLeft", "DPadRight",
		"LeftStick", "LeftStickUp", "LeftStickDown", "LeftStickLeft", "LeftStickRight",
		"RightStick", "RightStickUp", "RightStickDown", "RightStickLeft", "RightStickRight",
	};
	constexpr std::array GAME_PAD_AXIS_NAMES{ "LeftX", "LeftY", "RightX", "RightY", "LeftTrigger", "RightTrigger" };
	static_assert(GAME_PAD_BUTTON_NAMES.size() == static_cast<size_t>(GamePadButton::Count));
	static_assert(GAME_PAD_AXIS_NAMES.size() == static_cast<size_t>(GamePadAxis::Count));

	struct ControlName
	{
		const char* device;
		const char* name;
	};

	// SDL gives these two another name on each system, and the file must work on all of them
	constexpr const char* LEFT_WIN_NAME = "Left GUI";
	constexpr const char* RIGHT_WIN_NAME = "Right GUI";

	std::optional<KeyCode> FindKey(const char* name)
	{
		if (std::string_view(name) == LEFT_WIN_NAME) return KeyCode::LWIN;
		if (std::string_view(name) == RIGHT_WIN_NAME) return KeyCode::RWIN;

		const SDL_Scancode scancode = SDL_GetScancodeFromName(name);
		if (scancode == SDL_SCANCODE_UNKNOWN) return std::nullopt;
		return static_cast<KeyCode>(scancode);
	}

	// Returns nullptr for the few keys that have no name, or that share it with another key
	const char* GetKeyName(KeyCode key)
	{
		if (key == KeyCode::LWIN) return LEFT_WIN_NAME;
		if (key == KeyCode::RWIN) return RIGHT_WIN_NAME;

		const char* name = SDL_GetScancodeName(static_cast<SDL_Scancode>(key));
		return FindKey(name) == key ? name : nullptr;
	}

	ControlName GetControlName(const InputControl& control)
	{
		return std::visit([](auto value) -> ControlName
		{
			using Type = decltype(value);
			const auto index = static_cast<size_t>(value);
			if constexpr (std::is_same_v<Type, KeyCode>) return { "key", GetKeyName(value) };
			else if constexpr (std::is_same_v<Type, MouseButton>) return { "mouse", MOUSE_BUTTON_NAMES[index] };
			else if constexpr (std::is_same_v<Type, MouseAxis>) return { "mouseAxis", MOUSE_AXIS_NAMES[index] };
			else if constexpr (std::is_same_v<Type, GamePadButton>) return { "gamePad", GAME_PAD_BUTTON_NAMES[index] };
			else return { "gamePadAxis", GAME_PAD_AXIS_NAMES[index] };
		}, control);
	}

	template <class Type, size_t Size>
	std::optional<InputControl> FindName(const std::array<const char*, Size>& names, std::string_view name)
	{
		const auto iter = std::ranges::find(names, name, [](const char* text) { return std::string_view(text); });
		if (iter == names.end()) return std::nullopt;
		return static_cast<Type>(iter - names.begin());
	}

	std::optional<InputControl> FindControl(std::string_view device, const char* name)
	{
		if (device == "key") return FindKey(name);
		if (device == "mouse") return FindName<MouseButton>(MOUSE_BUTTON_NAMES, name);
		if (device == "mouseAxis") return FindName<MouseAxis>(MOUSE_AXIS_NAMES, name);
		if (device == "gamePad") return FindName<GamePadButton>(GAME_PAD_BUTTON_NAMES, name);
		if (device == "gamePadAxis") return FindName<GamePadAxis>(GAME_PAD_AXIS_NAMES, name);
		return std::nullopt;
	}

	// Reads one binding, such as { "key": "S", "scale": -1 }
	std::optional<InputBinding> ReadBinding(const rapidjson::Value& value)
	{
		if (!value.IsObject()) return std::nullopt;

		std::optional<InputControl> control;
		float scale = 1.0f;
		for (const auto& member : value.GetObject())
		{
			const std::string_view name = member.name.GetString();
			if (name == "scale")
			{
				if (!member.value.IsNumber()) return std::nullopt;
				scale = member.value.GetFloat();
			}
			else
			{
				if (control || !member.value.IsString()) return std::nullopt;
				control = FindControl(name, member.value.GetString());
				if (!control) return std::nullopt;
			}
		}
		if (!control) return std::nullopt;
		return InputBinding{ *control, scale };
	}

	struct ButtonState
	{
		bool isDown = false;
		bool wasDown = false; // in the last frame
	};

	// Axes are never down
	ButtonState GetButtonState(const InputSystem& input, int player, const InputControl& control)
	{
		bool isDown = false;
		bool isPressed = false;
		bool isReleased = false;
		if (const auto* key = std::get_if<KeyCode>(&control))
		{
			isDown = input.IsKeyDown(*key);
			isPressed = input.IsKeyPressed(*key);
			isReleased = input.IsKeyReleased(*key);
		}
		else if (const auto* mouse = std::get_if<MouseButton>(&control))
		{
			isDown = input.IsMouseDown(*mouse);
			isPressed = input.IsMousePressed(*mouse);
			isReleased = input.IsMouseReleased(*mouse);
		}
		else if (const auto* button = std::get_if<GamePadButton>(&control))
		{
			isDown = input.IsGamePadButtonDown(player, *button);
			isPressed = input.IsGamePadButtonPressed(player, *button);
			isReleased = input.IsGamePadButtonReleased(player, *button);
		}
		return { isDown, isReleased || (isDown && !isPressed) };
	}

	// An action with two keys is pressed with the first one and released with the last one
	ButtonState GetActionState(const InputSystem& input, int player, const std::vector<InputBinding>& bindings)
	{
		ButtonState action;
		for (const auto& binding : bindings)
		{
			const ButtonState state = GetButtonState(input, player, binding.control);
			action.isDown |= state.isDown;
			action.wasDown |= state.wasDown;
		}
		return action;
	}
}

void InputActionMap::Bind(std::string_view action, InputControl control, float scale)
{
	auto iter = mActions.find(action);
	if (iter == mActions.end())
	{
		iter = mActions.emplace(action, std::vector<InputBinding>{}).first;
	}
	iter->second.push_back({ control, scale });
}

void InputActionMap::ClearBindings(std::string_view action)
{
	if (const auto iter = mActions.find(action); iter != mActions.end())
	{
		iter->second.clear();
	}
}

bool InputActionMap::HasAction(std::string_view action) const
{
	return mActions.find(action) != mActions.end();
}

const std::vector<InputBinding>& InputActionMap::GetBindings(std::string_view action) const
{
	const auto iter = mActions.find(action);
	OMEGAASSERT(iter != mActions.end(), "InputActionMap -- Unknown action: %s", std::string(action).c_str());
	static const std::vector<InputBinding> sNoBindings;
	return iter != mActions.end() ? iter->second : sNoBindings;
}

bool InputActionMap::IsDown(const InputSystem& input, std::string_view action) const
{
	return GetActionState(input, mPlayer, GetBindings(action)).isDown;
}

bool InputActionMap::IsPressed(const InputSystem& input, std::string_view action) const
{
	const ButtonState state = GetActionState(input, mPlayer, GetBindings(action));
	return state.isDown && !state.wasDown;
}

bool InputActionMap::IsReleased(const InputSystem& input, std::string_view action) const
{
	const ButtonState state = GetActionState(input, mPlayer, GetBindings(action));
	return !state.isDown && state.wasDown;
}

float InputActionMap::GetValue(const InputSystem& input, std::string_view action) const
{
	float mouse = 0.0f;
	float held = 0.0f;
	float limit = 0.0f;
	for (const auto& [control, scale] : GetBindings(action))
	{
		if (const auto* mouseAxis = std::get_if<MouseAxis>(&control))
		{
			mouse += input.GetMouseAxis(*mouseAxis) * scale;
			continue;
		}

		const auto* gamePadAxis = std::get_if<GamePadAxis>(&control);
		const float value = gamePadAxis != nullptr
			? input.GetGamePadAxis(mPlayer, *gamePadAxis)
			: static_cast<float>(GetButtonState(input, mPlayer, control).isDown);
		held += value * scale;
		limit = std::max(limit, std::abs(scale));
	}
	return mouse + std::clamp(held, -limit, limit);
}

std::optional<InputControl> InputActionMap::FindPressedControl(const InputSystem& input) const
{
	for (uint32_t i = 0; i < KEY_COUNT; ++i)
	{
		const auto key = static_cast<KeyCode>(i);
		if (input.IsKeyPressed(key) && GetKeyName(key) != nullptr) return key;
	}
	for (uint32_t i = 0; i < MOUSE_BUTTON_NAMES.size(); ++i)
	{
		const auto button = static_cast<MouseButton>(i);
		if (input.IsMousePressed(button)) return button;
	}
	for (uint32_t i = 0; i < GAME_PAD_BUTTON_NAMES.size(); ++i)
	{
		const auto button = static_cast<GamePadButton>(i);
		if (input.IsGamePadButtonPressed(mPlayer, button)) return button;
	}
	return std::nullopt;
}

bool InputActionMap::Load(const std::filesystem::path& path)
{
	std::ifstream file(path, std::ios::binary);
	if (!file)
	{
		LOG("InputActionMap -- Failed to open %s", path.string().c_str());
		return false;
	}
	const std::string text{ std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };

	rapidjson::Document document;
	document.Parse(text.c_str(), text.size());
	if (document.HasParseError() || !document.IsObject())
	{
		LOG("InputActionMap -- %s is not a valid JSON object", path.string().c_str());
		return false;
	}

	auto actions = mActions;
	for (const auto& action : document.GetObject())
	{
		if (!action.value.IsArray())
		{
			LOG("InputActionMap -- The action %s needs a list of controls", action.name.GetString());
			return false;
		}

		std::vector<InputBinding> bindings;
		for (const auto& value : action.value.GetArray())
		{
			const auto binding = ReadBinding(value);
			if (!binding)
			{
				LOG("InputActionMap -- The action %s has an unknown control", action.name.GetString());
				return false;
			}
			bindings.push_back(*binding);
		}
		actions.insert_or_assign(action.name.GetString(), std::move(bindings));
	}
	mActions = std::move(actions);
	return true;
}

bool InputActionMap::Save(const std::filesystem::path& path) const
{
	rapidjson::StringBuffer buffer;
	rapidjson::PrettyWriter writer(buffer);
	writer.StartObject();
	for (const auto& [action, bindings] : mActions)
	{
		writer.Key(action.c_str());
		writer.StartArray();
		for (const auto& [control, scale] : bindings)
		{
			const auto [device, name] = GetControlName(control);
			if (name == nullptr)
			{
				LOG("InputActionMap -- The action %s has a key without a name", action.c_str());
				return false;
			}
			writer.StartObject();
			writer.Key(device);
			writer.String(name);
			if (scale != 1.0f)
			{
				writer.Key("scale");
				writer.Double(scale);
			}
			writer.EndObject();
		}
		writer.EndArray();
	}
	writer.EndObject();

	std::ofstream file(path, std::ios::binary);
	file.write(buffer.GetString(), static_cast<std::streamsize>(buffer.GetSize()));
	file.close();
	return !file.fail();
}
