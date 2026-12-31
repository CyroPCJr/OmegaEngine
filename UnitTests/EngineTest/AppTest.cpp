#include <OmegaEngine/Inc/Omega.h>
#include <gtest/gtest.h>
#include <SDL3/SDL.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>

using namespace Omega;

namespace EngineTest
{
	class CountingState : public AppState
	{
	public:
		void Initialize() override { ++sInitialized; }
		void Terminate() override { ++sTerminated; }
		void Update([[maybe_unused]] float deltaTime) override
		{
			++sUpdated;
			if (sOnUpdate)
			{
				sOnUpdate();
			}
		}
		void Render() override { ++sRendered; }

		static void Reset(std::function<void()> onUpdate)
		{
			sInitialized = sTerminated = sUpdated = sRendered = 0;
			sOnUpdate = std::move(onUpdate);
		}

		// CI sets this variable where there must be a GPU, so that the tests cannot be skipped there
		static bool IsGpuMissing() { return sInitialized == 0 && std::getenv("OMEGA_REQUIRE_GPU") == nullptr; }

		static inline int sInitialized = 0;
		static inline int sTerminated = 0;
		static inline int sUpdated = 0;
		static inline int sRendered = 0;
		static inline std::function<void()> sOnUpdate;
	};

	TEST(AppTest, RunsUntilTheWindowIsClosed)
	{
		CountingState::Reset([]
		{
			if (CountingState::sUpdated == 3)
			{
				SDL_Event event{};
				event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
				SDL_PushEvent(&event);
			}
		});

		App app;
		app.AddState<CountingState>("Counting");
		app.Run({ "AppTest", 320u, 240u });
		if (CountingState::IsGpuMissing())
		{
			GTEST_SKIP() << "No GPU device";
		}

		ASSERT_EQ(CountingState::sUpdated, 3);
		ASSERT_EQ(CountingState::sRendered, 3);
		ASSERT_EQ(CountingState::sInitialized, 1);
		ASSERT_EQ(CountingState::sTerminated, 1);
	}

	TEST(AppTest, EscapeQuits)
	{
		CountingState::Reset([]
		{
			SDL_Event event{};
			event.type = SDL_EVENT_KEY_DOWN;
			event.key.scancode = SDL_SCANCODE_ESCAPE;
			event.key.down = true;
			SDL_PushEvent(&event);
		});

		App app;
		app.AddState<CountingState>("Counting");
		app.Run({ "AppTest", 320u, 240u });
		if (CountingState::IsGpuMissing())
		{
			GTEST_SKIP() << "No GPU device";
		}

		// The key arrives in the second frame and quits before the third
		ASSERT_EQ(CountingState::sUpdated, 2);
		ASSERT_EQ(CountingState::sTerminated, 1);
	}
	TEST(AppTest, WritesTheLogFile)
	{
		CountingState::Reset([]
		{
			SDL_Event event{};
			event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
			SDL_PushEvent(&event);
		});

		const auto path = std::filesystem::temp_directory_path() / "OmegaAppTest.log";
		App app;
		app.AddState<CountingState>("Counting");
		app.Run({ .appName = "AppTest", .windowWidth = 320u, .windowHeight = 240u, .logFile = path });
		Core::CloseLogFile();

		std::ifstream file(path);
		const std::string content{ std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
		file.close();
		std::filesystem::remove(path);
		// The app writes this before it needs a GPU
		EXPECT_NE(content.find("App -- Running"), std::string::npos) << content;
	}
}
