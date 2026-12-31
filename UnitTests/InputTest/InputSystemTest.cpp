#include <Input/Inc/Input.h>
#include <gtest/gtest.h>
#include <SDL3/SDL.h>

using namespace Omega;
using namespace Omega::Input;

namespace InputTest
{
	class InputSystemTest : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			ASSERT_TRUE(mWindow.Initialize("InputSystemTest", 320u, 240u));
			mInput.Initialize(mWindow);
			Update();
		}

		void TearDown() override
		{
			mInput.Terminate();
			mWindow.Terminate();
		}

		void Update()
		{
			mWindow.ProcessMessage();
			mInput.Update();
		}

		static void PushKey(SDL_Scancode scancode, bool down)
		{
			SDL_Event event{};
			event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
			event.key.scancode = scancode;
			event.key.down = down;
			ASSERT_TRUE(SDL_PushEvent(&event));
		}

		static void PushMouseMove(float x, float y, float moveX = 0.0f, float moveY = 0.0f)
		{
			SDL_Event event{};
			event.type = SDL_EVENT_MOUSE_MOTION;
			event.motion.x = x;
			event.motion.y = y;
			event.motion.xrel = moveX;
			event.motion.yrel = moveY;
			ASSERT_TRUE(SDL_PushEvent(&event));
		}

		Core::Window mWindow;
		InputSystem mInput;
	};

	TEST_F(InputSystemTest, KeyIsPressedOnlyInTheFirstFrame)
	{
		PushKey(SDL_SCANCODE_W, true);
		Update();
		ASSERT_TRUE(mInput.IsKeyDown(KeyCode::W));
		ASSERT_TRUE(mInput.IsKeyPressed(KeyCode::W));
		ASSERT_FALSE(mInput.IsKeyDown(KeyCode::S));

		Update();
		ASSERT_TRUE(mInput.IsKeyDown(KeyCode::W));
		ASSERT_FALSE(mInput.IsKeyPressed(KeyCode::W));
		ASSERT_FALSE(mInput.IsKeyReleased(KeyCode::W));

		PushKey(SDL_SCANCODE_W, false);
		Update();
		ASSERT_FALSE(mInput.IsKeyDown(KeyCode::W));
		ASSERT_TRUE(mInput.IsKeyReleased(KeyCode::W));

		Update();
		ASSERT_FALSE(mInput.IsKeyReleased(KeyCode::W));
	}

	TEST_F(InputSystemTest, LeftAndRightShiftAreDifferentKeys)
	{
		PushKey(SDL_SCANCODE_LSHIFT, true);
		Update();
		ASSERT_TRUE(mInput.IsKeyDown(KeyCode::LSHIFT));
		ASSERT_FALSE(mInput.IsKeyDown(KeyCode::RSHIFT));
	}

	TEST_F(InputSystemTest, MouseMovesAndTouchesTheEdges)
	{
		PushMouseMove(100.0f, 100.0f);
		Update();
		ASSERT_EQ(mInput.GetMouseMoveX(), 0);
		ASSERT_FALSE(mInput.IsMouseLeftEdge());

		PushMouseMove(0.0f, 239.0f);
		Update();
		ASSERT_EQ(mInput.GetMouseMoveX(), -100);
		ASSERT_EQ(mInput.GetMouseMoveY(), 139);
		ASSERT_EQ(mInput.GetMouseScreenX(), 0);
		ASSERT_EQ(mInput.GetMouseScreenY(), 239);
		ASSERT_TRUE(mInput.IsMouseLeftEdge());
		ASSERT_TRUE(mInput.IsMouseBottomEdge());
		ASSERT_FALSE(mInput.IsMouseRightEdge());
		ASSERT_FALSE(mInput.IsMouseTopEdge());
	}

	TEST_F(InputSystemTest, MouseButtonsAndWheel)
	{
		SDL_Event event{};
		event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
		event.button.button = SDL_BUTTON_RIGHT;
		event.button.down = true;
		ASSERT_TRUE(SDL_PushEvent(&event));

		event = {};
		event.type = SDL_EVENT_MOUSE_WHEEL;
		event.wheel.y = 2.0f;
		ASSERT_TRUE(SDL_PushEvent(&event));

		Update();
		ASSERT_TRUE(mInput.IsMousePressed(MouseButton::RBUTTON));
		ASSERT_FALSE(mInput.IsMouseDown(MouseButton::LBUTTON));
		ASSERT_FLOAT_EQ(mInput.GetMouseMoveZ(), 2.0f);
		ASSERT_FLOAT_EQ(mInput.GetMouseAxis(MouseAxis::Wheel), 2.0f);

		event = {};
		event.type = SDL_EVENT_MOUSE_BUTTON_UP;
		event.button.button = SDL_BUTTON_RIGHT;
		ASSERT_TRUE(SDL_PushEvent(&event));
		Update();
		ASSERT_TRUE(mInput.IsMouseReleased(MouseButton::RBUTTON));
		ASSERT_FLOAT_EQ(mInput.GetMouseMoveZ(), 2.0f);
		ASSERT_FLOAT_EQ(mInput.GetMouseAxis(MouseAxis::Wheel), 0.0f);
	}

	TEST_F(InputSystemTest, RelativeModeSumsTheMovementAndIgnoresThePosition)
	{
		PushMouseMove(0.0f, 100.0f);
		Update();
		ASSERT_TRUE(mInput.IsMouseLeftEdge());

		if (!mInput.SetMouseRelativeMode(true))
		{
			GTEST_SKIP() << SDL_GetError();
		}
		ASSERT_TRUE(mInput.IsMouseRelativeMode());
		ASSERT_FALSE(mInput.IsMouseLeftEdge());

		// The cursor is stuck at the edge, but the mouse continues to move
		PushMouseMove(0.0f, 100.0f, -30.25f, 0.0f);
		PushMouseMove(0.0f, 100.0f, -30.25f, 4.0f);
		Update();
		EXPECT_FLOAT_EQ(mInput.GetMouseAxis(MouseAxis::X), -60.5f);
		EXPECT_FLOAT_EQ(mInput.GetMouseAxis(MouseAxis::Y), 4.0f);
		EXPECT_EQ(mInput.GetMouseMoveX(), -60);
		EXPECT_EQ(mInput.GetMouseMoveY(), 4);

		// The half pixel that was left is not lost
		PushMouseMove(0.0f, 100.0f, -0.5f, 0.0f);
		Update();
		EXPECT_EQ(mInput.GetMouseMoveX(), -1);

		Update();
		EXPECT_FLOAT_EQ(mInput.GetMouseAxis(MouseAxis::X), 0.0f);
		EXPECT_EQ(mInput.GetMouseMoveX(), 0);
	}

	TEST_F(InputSystemTest, LeavingTheRelativeModeIsNotAMovement)
	{
		PushMouseMove(100.0f, 100.0f);
		Update();
		if (!mInput.SetMouseRelativeMode(true))
		{
			GTEST_SKIP() << SDL_GetError();
		}
		ASSERT_TRUE(mInput.SetMouseRelativeMode(false));

		PushMouseMove(160.0f, 120.0f);
		Update();
		EXPECT_EQ(mInput.GetMouseMoveX(), 0);
		EXPECT_EQ(mInput.GetMouseScreenX(), 160);

		PushMouseMove(170.0f, 120.0f);
		Update();
		EXPECT_EQ(mInput.GetMouseMoveX(), 10);
	}

	TEST_F(InputSystemTest, GamePad)
	{
		ASSERT_FALSE(mInput.IsGamePadConnected(0));

		SDL_VirtualJoystickDesc description;
		SDL_INIT_INTERFACE(&description);
		description.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		description.naxes = SDL_GAMEPAD_AXIS_COUNT;
		description.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		const SDL_JoystickID id = SDL_AttachVirtualJoystick(&description);
		ASSERT_NE(id, 0u) << SDL_GetError();
		Update();
		ASSERT_TRUE(mInput.IsGamePadConnected(0));
		ASSERT_FALSE(mInput.IsGamePadConnected(1));

		SDL_Joystick* joystick = SDL_OpenJoystick(id);
		ASSERT_NE(joystick, nullptr);
		SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, true);
		SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTY, SDL_JOYSTICK_AXIS_MIN);
		SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX, 3000); // inside the dead zone
		Update();
		EXPECT_TRUE(mInput.IsAPressed(0));
		EXPECT_TRUE(mInput.IsGamePadButtonPressed(0, GamePadButton::A));
		EXPECT_TRUE(mInput.IsGamePadButtonPressed(0, GamePadButton::LeftStickUp));
		EXPECT_FALSE(mInput.IsBPressed(0));
		EXPECT_TRUE(mInput.IsLeftThumbStickUp(0));
		EXPECT_FLOAT_EQ(mInput.GetLeftAnalogY(0), 1.0f);
		EXPECT_FLOAT_EQ(mInput.GetLeftAnalogX(0), 0.0f);

		Update();
		EXPECT_TRUE(mInput.IsGamePadButtonDown(0, GamePadButton::A));
		EXPECT_FALSE(mInput.IsGamePadButtonPressed(0, GamePadButton::A));

		SDL_CloseJoystick(joystick);
		ASSERT_TRUE(SDL_DetachVirtualJoystick(id));
		Update();
		EXPECT_FALSE(mInput.IsGamePadConnected(0));
		EXPECT_FALSE(mInput.IsAPressed(0));
		EXPECT_TRUE(mInput.IsGamePadButtonReleased(0, GamePadButton::A));
	}
}
