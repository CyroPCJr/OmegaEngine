// Measures the work of the CPU with one thread and with all of them, without opening a window
#include <Core/Inc/Core.h>
#include <Graphics/Inc/Animator.h>
#include <Graphics/Inc/Graphics.h>
#include <Graphics/Inc/ModelLoader.h>
#include <Physics/Inc/Physics.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

using namespace Omega::Core;
using namespace Omega::Graphics;
using namespace Omega::Math;
using namespace Omega::Physics;

namespace
{
	constexpr float FRAME_TIME = 1.0f / 60.0f;

	// The tests run every example for a short time
	int sRepetitions = 20;

	// The time of the fastest repetition, in milliseconds, because the other programs only make it slower
	template <class Function>
	float Measure(Function&& function)
	{
		using Clock = std::chrono::steady_clock;
		float result = std::numeric_limits<float>::max();
		for (int i = 0; i < sRepetitions; ++i)
		{
			const auto start = Clock::now();
			function();
			result = std::min(result, std::chrono::duration<float, std::milli>(Clock::now() - start).count());
		}
		return result;
	}

	// Calls function(jobSystem)
	template <class Function>
	void Compare(const char* name, Function&& function)
	{
		JobSystem oneThread(1);
		JobSystem allThreads;
		const float single = Measure([&] { function(oneThread); });
		const float parallel = Measure([&] { function(allThreads); });
		LOG("CpuBenchmark -- %s: %.3f ms with 1 thread, %.3f ms with %u (%.1f times faster)", name, single, parallel, allThreads.GetThreadCount(), single / parallel);
	}

	void MeasureThreads()
	{
		JobSystem jobSystem;
		const float time = Measure([&jobSystem] { jobSystem.ParallelFor(1024, 1, [](size_t, size_t) {}); });
		LOG("CpuBenchmark -- Wake %u threads and wait for them: %.3f ms", jobSystem.GetThreadCount(), time);
	}

	void MeasureModels()
	{
		static constexpr const char* MODELS[] =
		{
			"../../Assets/Models/Breaking_Dance/Breakdance.model",
			"../../Assets/Models/Capoeira/Capoeira.model",
			"../../Assets/Models/Samba/SambaDancing.model",
			"../../Assets/Models/Taunt/Taunt.model"
		};
		Compare("Read 4 models, without the images", [](JobSystem& jobSystem)
		{
			jobSystem.ParallelFor(std::size(MODELS), 1, [](size_t begin, size_t end)
			{
				for (size_t i = begin; i < end; ++i)
				{
					ModelData model;
					if (!ModelLoader::LoadModel(MODELS[i], model)
						|| !ModelLoader::LoadSkeleton(MODELS[i], model.skeleton)
						|| !ModelLoader::LoadAnimationSet(MODELS[i], model.animationSet))
					{
						LOG("CpuBenchmark -- Failed to read %s", MODELS[i]);
					}
				}
			});
		});
	}

	void MeasureAnimations()
	{
		const std::filesystem::path fileName = "../../Assets/Models/Samba/SambaDancing.model";
		Model model; // without the GPU resources
		if (!ModelLoader::LoadSkeleton(fileName, model.skeleton) || !ModelLoader::LoadAnimationSet(fileName, model.animationSet)) return;

		for (const size_t count : { 10u, 100u })
		{
			std::vector<Animator> animators(count);
			for (size_t i = 0; i < count; ++i)
			{
				animators[i].Initialize(model);
				animators[i].PlayAnimation(0);
				animators[i].SetTime(static_cast<float>(i));
			}
			const std::string name = "Animate " + std::to_string(count) + " characters";
			Compare(name.c_str(), [&animators](JobSystem& jobSystem)
			{
				jobSystem.ParallelFor(animators.size(), 4, [&animators](size_t begin, size_t end)
				{
					for (size_t i = begin; i < end; ++i)
					{
						animators[i].Update(FRAME_TIME);
					}
				});
			});
		}
	}

	// The physics still uses one thread
	void MeasurePhysics()
	{
		PhysicsWorld world;
		world.Initilize({});
		world.AddStaticPlane({ Vector3::YAxis, 0.0f });
		for (int i = 0; i < 300; ++i)
		{
			const Vector3 position{ static_cast<float>(i % 6) * 3.0f, static_cast<float>(i / 30) + 0.5f, static_cast<float>(i / 6 % 5) * 3.0f };
			world.AddRigidBody(RigidBody::CreateBox({ Quaternion::Identity, position, Vector3(0.5f) }, 1.0f));
		}
		for (int i = 0; i < 60; ++i)
		{
			world.Update(FRAME_TIME); // until the boxes touch each other
		}
		LOG("CpuBenchmark -- Physics of 300 boxes in 30 stacks: %.3f ms with 1 thread", Measure([&world] { world.Update(FRAME_TIME); }));
	}
}

int main()
{
	// The paths of the assets start two levels above the executable, wherever it was called from
	if (const char* basePath = SDL_GetBasePath())
	{
		std::error_code error;
		std::filesystem::current_path(reinterpret_cast<const char8_t*>(basePath), error);
	}
	if (SDL_getenv("OMEGA_EXIT_AFTER_FRAMES") != nullptr)
	{
		sRepetitions = 1;
	}

	MeasureThreads();
	MeasureModels();
	MeasureAnimations();
	MeasurePhysics();
	return 0;
}
