#include "pch.h"
#include <gtest/gtest.h>
#include <SDL3/SDL.h>

using namespace Omega::Core;

namespace CoreTest
{
	class WindowTest : public ::testing::Test
	{
	protected:
		void SetUp() override { ASSERT_TRUE(mWindow.Initialize("WindowTest", 320u, 240u)); }
		void TearDown() override { mWindow.Terminate(); }

		Window mWindow;
	};

	TEST_F(WindowTest, StaysActiveWithoutCloseEvent)
	{
		mWindow.ProcessMessage();
		ASSERT_NE(mWindow.GetWindow(), nullptr);
		ASSERT_TRUE(mWindow.IsActive());
	}

	TEST_F(WindowTest, CloseEventDeactivates)
	{
		SDL_Event event{};
		event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
		ASSERT_TRUE(SDL_PushEvent(&event));

		mWindow.ProcessMessage();
		ASSERT_FALSE(mWindow.IsActive());
	}

	TEST_F(WindowTest, CanBeInitializedAgain)
	{
		mWindow.Terminate();
		ASSERT_FALSE(mWindow.IsActive());
		ASSERT_EQ(mWindow.GetWindow(), nullptr);

		ASSERT_TRUE(mWindow.Initialize("WindowTest", 320u, 240u));
		ASSERT_TRUE(mWindow.IsActive());
	}

	TEST_F(WindowTest, ForwardsEventsUntilHandlerIsRemoved)
	{
		int count = 0;
		const auto id = mWindow.GetEvents().Add([&count](const SDL_Event& event)
		{
			count += (event.type == SDL_EVENT_USER) ? 1 : 0;
		});

		SDL_Event event{};
		event.type = SDL_EVENT_USER;
		ASSERT_TRUE(SDL_PushEvent(&event));
		mWindow.ProcessMessage();
		ASSERT_EQ(count, 1);

		mWindow.GetEvents().Remove(id);
		ASSERT_TRUE(SDL_PushEvent(&event));
		mWindow.ProcessMessage();
		ASSERT_EQ(count, 1);
	}
}
