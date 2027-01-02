#include "Precompiled.h"
#include "JobSystem.h"
#include "DebugUtil.h"

#include <SDL3/SDL_cpuinfo.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_thread.h>

#if defined(__APPLE__)
#include <pthread/qos.h>
#endif

using namespace Omega::Core;

namespace
{
	std::unique_ptr<JobSystem> sJobSystem;

	// True while the thread runs the body of a ParallelFor
	thread_local bool sIsInsideJob = false;
}

void JobSystem::StaticInitialize(uint32_t threadCount)
{
	OMEGAASSERT(sJobSystem == nullptr, "JobSystem -- System already initialized.");
	sJobSystem = std::make_unique<JobSystem>(threadCount);
	LOG("JobSystem -- System initialized with %u threads.", sJobSystem->GetThreadCount());
}

void JobSystem::StaticTerminate()
{
	if (sJobSystem != nullptr)
	{
		sJobSystem.reset();
		LOG("JobSystem -- System terminated.");
	}
}

JobSystem* JobSystem::Get() noexcept
{
	return sJobSystem.get();
}

JobSystem::JobSystem(uint32_t threadCount)
{
	if (threadCount == 0)
	{
		threadCount = static_cast<uint32_t>(std::max(SDL_GetNumLogicalCPUCores(), 1));
	}
	if (threadCount == 1) return;

	mWork = SDL_CreateSemaphore(0);
	mDone = SDL_CreateSemaphore(0);
	if (mWork == nullptr || mDone == nullptr)
	{
		LOG("JobSystem -- Failed to create a semaphore: %s", SDL_GetError());
		return;
	}

	const auto run = [](void* system)
	{
		static_cast<JobSystem*>(system)->RunWorker();
		return 0;
	};
	mThreads.reserve(threadCount - 1);
	for (uint32_t i = 1; i < threadCount; ++i)
	{
		SDL_Thread* thread = SDL_CreateThread(run, "OmegaJob", this);
		if (thread == nullptr)
		{
			LOG("JobSystem -- Failed to create a thread: %s", SDL_GetError());
			break;
		}
		mThreads.push_back(thread);
	}
}

JobSystem::~JobSystem()
{
	mStopping = true;
	for (size_t i = 0; i < mThreads.size(); ++i)
	{
		SDL_SignalSemaphore(mWork);
	}
	for (SDL_Thread* thread : mThreads)
	{
		SDL_WaitThread(thread, nullptr);
	}
	SDL_DestroySemaphore(mDone);
	SDL_DestroySemaphore(mWork);
}

void JobSystem::Run(const Job& job)
{
	OMEGAASSERT(job.partSize > 0, "JobSystem -- The parts cannot be empty.");
	if (job.count == 0) return;

	const size_t partSize = std::max<size_t>(job.partSize, 1);
	const size_t partCount = ((job.count - 1) / partSize) + 1;
	const auto wokenThreads = static_cast<uint32_t>(std::min(partCount - 1, mThreads.size())); // this thread also works
	if (wokenThreads == 0 || sIsInsideJob)
	{
		job.call(job.body, 0, job.count);
		return;
	}

	OMEGAASSERT(mBusyThreads == 0, "JobSystem -- Another thread is already using the system.");
	mJob = job;
	mJob.partSize = partSize;
	mNextItem = 0;
	mBusyThreads = wokenThreads;
	for (uint32_t i = 0; i < wokenThreads; ++i)
	{
		SDL_SignalSemaphore(mWork);
	}
	RunParts();
	SDL_WaitSemaphore(mDone);
}

// A fast core takes more parts than a slow one, because each thread takes the next part when it finishes one
void JobSystem::RunParts() noexcept
{
	sIsInsideJob = true;
	for (size_t begin = mNextItem.fetch_add(mJob.partSize); begin < mJob.count; begin = mNextItem.fetch_add(mJob.partSize))
	{
		mJob.call(mJob.body, begin, begin + std::min(mJob.partSize, mJob.count - begin));
	}
	sIsInsideJob = false;
}

void JobSystem::RunWorker() noexcept
{
#if defined(__APPLE__)
	// The frame waits for these threads, so they need the fast cores. SDL_SetCurrentThreadPriority would take the thread
	// out of this classification.
	pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif

	for (SDL_WaitSemaphore(mWork); !mStopping; SDL_WaitSemaphore(mWork))
	{
		RunParts();
		if (--mBusyThreads == 0)
		{
			SDL_SignalSemaphore(mDone);
		}
	}
}
