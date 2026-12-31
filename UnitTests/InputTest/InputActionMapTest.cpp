#include <Input/Inc/Input.h>
#include <gtest/gtest.h>
#include <SDL3/SDL.h>

#include <fstream>

using namespace Omega;
using namespace Omega::Input;

namespace InputTest
{
	class InputActionMapTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			ASSERT_TRUE(mWindow.Initialize("InputActionMapTest", 320u, 240u));
			mInput.Initialize(mWindow);
			Update();
		}

		void TearDown() override
		{
			mInput.Terminate();
			mWindow.Terminate();
			std::error_code error;
			std::filesystem::remove(mPath, error);
		}

		void Update()
		{
			mWindow.ProcessMessage();
			mInput.Update();
		}

		static void PushKey(KeyCode key, bool down)
		{
			SDL_Event event{};
			event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
			event.key.scancode = static_cast<SDL_Scancode>(key);
			event.key.down = down;
			ASSERT_TRUE(SDL_PushEvent(&event));
		}

		static void PushMouseMove(float x, float y)
		{
			SDL_Event event{};
			event.type = SDL_EVENT_MOUSE_MOTION;
			event.motion.x = x;
			event.motion.y = y;
			ASSERT_TRUE(SDL_PushEvent(&event));
		}

		void WriteFile(std::string_view text) const
		{
			std::ofstream(mPath, std::ios::binary) << text;
		}

		Core::Window mWindow;
		InputSystem mInput;
		InputActionMap mActions;

		// CTest runs each test in its own process, at the same time as the others
		const std::filesystem::path mPath = std::filesystem::temp_directory_path()
			/ (std::string("OmegaInput") + ::testing::UnitTest::GetInstance()->current_test_info()->name() + ".json");
	};

	TEST_F(InputActionMapTest, TwoKeysOfAnActionAreOnePress)
	{
		mActions.Bind("Jump", KeyCode::SPACE);
		mActions.Bind("Jump", KeyCode::J);
		ASSERT_FALSE(mActions.IsDown(mInput, "Jump"));

		PushKey(KeyCode::SPACE, true);
		Update();
		ASSERT_TRUE(mActions.IsPressed(mInput, "Jump"));

		// The other key does not press it again
		PushKey(KeyCode::J, true);
		Update();
		ASSERT_TRUE(mActions.IsDown(mInput, "Jump"));
		ASSERT_FALSE(mActions.IsPressed(mInput, "Jump"));

		// Changing keys in the same frame does not release it
		PushKey(KeyCode::SPACE, false);
		Update();
		ASSERT_TRUE(mActions.IsDown(mInput, "Jump"));
		ASSERT_FALSE(mActions.IsReleased(mInput, "Jump"));

		PushKey(KeyCode::J, false);
		Update();
		ASSERT_FALSE(mActions.IsDown(mInput, "Jump"));
		ASSERT_TRUE(mActions.IsReleased(mInput, "Jump"));

		Update();
		ASSERT_FALSE(mActions.IsReleased(mInput, "Jump"));
	}

	TEST_F(InputActionMapTest, OppositeKeysCancelAndEqualKeysDoNotAdd)
	{
		mActions.Bind("Move", KeyCode::W);
		mActions.Bind("Move", KeyCode::UP);
		mActions.Bind("Move", KeyCode::S, -1.0f);

		PushKey(KeyCode::W, true);
		PushKey(KeyCode::UP, true);
		Update();
		ASSERT_FLOAT_EQ(mActions.GetValue(mInput, "Move"), 1.0f);

		PushKey(KeyCode::UP, false);
		PushKey(KeyCode::S, true);
		Update();
		ASSERT_FLOAT_EQ(mActions.GetValue(mInput, "Move"), 0.0f);

		PushKey(KeyCode::W, false);
		Update();
		ASSERT_FLOAT_EQ(mActions.GetValue(mInput, "Move"), -1.0f);
	}

	TEST_F(InputActionMapTest, MouseHasNoLimitAndIsNeverDown)
	{
		mActions.Bind("Turn", MouseAxis::X, 0.5f);
		PushMouseMove(100.0f, 100.0f);
		Update();
		PushMouseMove(140.0f, 100.0f);
		Update();
		ASSERT_FLOAT_EQ(mActions.GetValue(mInput, "Turn"), 20.0f);
		ASSERT_FALSE(mActions.IsDown(mInput, "Turn"));
	}

	TEST_F(InputActionMapTest, GamePadOfThePlayer)
	{
		mActions.Bind("Jump", GamePadButton::A);
		mActions.Bind("Move", GamePadAxis::LeftY);

		SDL_VirtualJoystickDesc description;
		SDL_INIT_INTERFACE(&description);
		description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		description.naxes = SDL_GAMEPAD_AXIS_COUNT;
		description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		const SDL_JoystickID id = SDL_AttachVirtualJoystick(&description);
		ASSERT_NE(id, 0u) << SDL_GetError();
		SDL_Joystick* joystick = SDL_OpenJoystick(id);
		ASSERT_NE(joystick, nullptr);
		Update();

		SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true);
		SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTY, SDL_JOYSTICK_AXIS_MIN);
		Update();
		EXPECT_TRUE(mActions.IsPressed(mInput, "Jump"));
		EXPECT_FLOAT_EQ(mActions.GetValue(mInput, "Move"), 1.0f);
		EXPECT_EQ(mActions.FindPressedControl(mInput), InputControl(GamePadButton::A));

		mActions.SetPlayer(1);
		EXPECT_FALSE(mActions.IsDown(mInput, "Jump"));
		EXPECT_FLOAT_EQ(mActions.GetValue(mInput, "Move"), 0.0f);

		SDL_CloseJoystick(joystick);
		ASSERT_TRUE(SDL_DetachVirtualJoystick(id));
	}

	TEST_F(InputActionMapTest, PlayerChangesTheKey)
	{
		mActions.Bind("Jump", KeyCode::SPACE);
		ASSERT_FALSE(mActions.FindPressedControl(mInput).has_value());

		PushKey(KeyCode::K, true);
		Update();
		const auto control = mActions.FindPressedControl(mInput);
		ASSERT_EQ(control, InputControl(KeyCode::K));

		mActions.ClearBindings("Jump");
		ASSERT_TRUE(mActions.HasAction("Jump"));
		ASSERT_FALSE(mActions.IsDown(mInput, "Jump"));

		mActions.Bind("Jump", *control);
		ASSERT_TRUE(mActions.IsDown(mInput, "Jump"));
	}

	TEST_F(InputActionMapTest, SavesAndLoadsEveryControl)
	{
		for (uint32_t i = 0; i < SDL_SCANCODE_COUNT; ++i)
		{
			// The keys of KeyCode, which end in the right arrow, the numpad and the modifiers
			const bool isKeyCode = (i >= 4 && i <= 99 && i != 50 && i != 70 && i != 72) || (i >= 224 && i <= 231);
			if (isKeyCode)
			{
				mActions.Bind("Keys", static_cast<KeyCode>(i));
			}
		}
		mActions.Bind("Mouse", MouseButton::MBUTTON);
		mActions.Bind("Mouse", MouseAxis::Wheel, -0.25f);
		for (uint32_t i = 0; i < static_cast<uint32_t>(GamePadButton::Count); ++i)
		{
			mActions.Bind("GamePad", static_cast<GamePadButton>(i));
		}
		for (uint32_t i = 0; i < static_cast<uint32_t>(GamePadAxis::Count); ++i)
		{
			mActions.Bind("GamePad", static_cast<GamePadAxis>(i), 0.1f);
		}
		mActions.Bind("Empty", KeyCode::E);
		mActions.ClearBindings("Empty");
		ASSERT_TRUE(mActions.Save(mPath));

		InputActionMap loaded;
		loaded.Bind("Empty", KeyCode::E);
		ASSERT_TRUE(loaded.Load(mPath));
		for (const char* action : { "Keys", "Mouse", "GamePad", "Empty" })
		{
			ASSERT_EQ(loaded.GetBindings(action), mActions.GetBindings(action)) << action;
		}
	}

	TEST_F(InputActionMapTest, LoadKeepsTheActionsThatAreNotInTheFile)
	{
		mActions.Bind("Jump", KeyCode::SPACE);
		mActions.Bind("Run", KeyCode::LSHIFT);
		WriteFile(R"({ "Jump": [ { "key": "K" }, { "gamePad": "A" } ] })");
		ASSERT_TRUE(mActions.Load(mPath));

		const std::vector<InputBinding> jump{ { KeyCode::K }, { GamePadButton::A } };
		const std::vector<InputBinding> run{ { KeyCode::LSHIFT } };
		ASSERT_EQ(mActions.GetBindings("Jump"), jump);
		ASSERT_EQ(mActions.GetBindings("Run"), run);
	}

	TEST_F(InputActionMapTest, InvalidFileChangesNothing)
	{
		mActions.Bind("Jump", KeyCode::SPACE);
		const std::vector<InputBinding> jump{ { KeyCode::SPACE } };
		ASSERT_FALSE(mActions.Load(mPath)); // there is no file

		for (const char* text : {
			"",
			"[]",
			R"({ "Jump": )",
			R"({ "Jump": "Space" })",
			R"({ "Jump": [ "Space" ] })",
			R"({ "Jump": [ {} ] })",
			R"({ "Jump": [ { "scale": 1 } ] })",
			R"({ "Jump": [ { "key": 44 } ] })",
			R"({ "Jump": [ { "key": "" } ] })",
			R"({ "Jump": [ { "key": "NoSuchKey" } ] })",
			R"({ "Jump": [ { "gamePad": "Z" } ] })",
			R"({ "Jump": [ { "keyboard": "K" } ] })",
			R"({ "Jump": [ { "key": "K", "gamePad": "A" } ] })",
			R"({ "Jump": [ { "key": "K", "scale": "1" } ] })",
			R"({ "Jump": [ { "key": "K" } ], "Run": [ { "key": "NoSuchKey" } ] })" })
		{
			WriteFile(text);
			ASSERT_FALSE(mActions.Load(mPath)) << text;
			ASSERT_EQ(mActions.GetBindings("Jump"), jump) << text;
			ASSERT_FALSE(mActions.HasAction("Run")) << text;
		}
	}
}
