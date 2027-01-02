#pragma once

#include "Common.h"

struct SDL_Semaphore;
struct SDL_Thread;

namespace Omega::Core
{
	// Threads that sleep until there is work, and then share it with the thread that asked for it
	class JobSystem final
	{
	public:
		// With a thread count of zero, there is one thread for each core. The count includes the thread that calls
		// ParallelFor, so with one everything runs on it, which helps to debug.
		static void StaticInitialize(uint32_t threadCount = 0);
		static void StaticTerminate();
		// Null before StaticInitialize. The function ParallelFor also works without it.
		static JobSystem* Get() noexcept;

		explicit JobSystem(uint32_t threadCount = 0);
		~JobSystem();

		JobSystem(const JobSystem&) = delete;
		JobSystem(JobSystem&&) = delete;
		JobSystem& operator=(const JobSystem&) = delete;
		JobSystem& operator=(JobSystem&&) = delete;

		// Can be less than what was asked for, if the system has no more threads to give
		uint32_t GetThreadCount() const noexcept { return static_cast<uint32_t>(mThreads.size()) + 1; }

		// Calls body(begin, end) for parts of up to partSize items, in any order and in many threads, and returns when all
		// of them are done. Only one thread can call it at a time. From inside of a body, it runs in the same thread.
		// Each part should take at least some tens of microseconds, because waking the threads has a cost.
		// The body cannot throw.
		template <class Body>
		void ParallelFor(size_t count, size_t partSize, Body&& body)
		{
			using Type = std::remove_reference_t<Body>;
			const auto call = [](const void* data, size_t begin, size_t end)
			{
				(*static_cast<Type*>(const_cast<void*>(data)))(begin, end);
			};
			Run({ call, std::addressof(body), count, partSize });
		}

	private:
		struct Job
		{
			void (*call)(const void* body, size_t begin, size_t end) = nullptr;
			const void* body = nullptr;
			size_t count = 0;
			size_t partSize = 1;
		};

		void Run(const Job& job);
		void RunParts() noexcept;
		void RunWorker() noexcept;

		std::vector<SDL_Thread*> mThreads;
		SDL_Semaphore* mWork = nullptr; // counts the threads that have to wake up
		SDL_Semaphore* mDone = nullptr;

		// They only change while the threads sleep
		Job mJob;
		bool mStopping = false;

		std::atomic<size_t> mNextItem = 0;
		std::atomic<uint32_t> mBusyThreads = 0;
	};

	// Uses the threads of the JobSystem, or only the current one when the system is not initialized
	template <class Body>
	void ParallelFor(size_t count, size_t partSize, Body&& body)
	{
		if (JobSystem* jobSystem = JobSystem::Get())
		{
			jobSystem->ParallelFor(count, partSize, body);
		}
		else if (count > 0)
		{
			body(size_t{ 0 }, count);
		}
	}
}
