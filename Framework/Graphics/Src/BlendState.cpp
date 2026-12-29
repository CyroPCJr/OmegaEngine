#include "Precompiled.h"
#include "BlendState.h"

#include "GpuContext.h"

using namespace Omega::Graphics;

void BlendState::ClearState()
{
	if (GpuContext* context = GetGpuContext())
	{
		context->blendMode = Mode::Opaque;
	}
}

void BlendState::Initialize(Mode mode)
{
	mMode = mode;
}

void BlendState::Terminate()
{
	mMode = Mode::Opaque;
}

void BlendState::Bind() const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->blendMode = mMode;
	}
}
