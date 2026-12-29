#include "Precompiled.h"
#include "RasterizerState.h"

#include "GpuContext.h"

using namespace Omega::Graphics;

void RasterizerState::Initialize(CullMode cullMode, FillMode fillMode)
{
	mCullMode = cullMode;
	mFillMode = fillMode;
}

void RasterizerState::Terminate()
{
	mCullMode = CullMode::Back;
	mFillMode = FillMode::Solid;
}

void RasterizerState::Set()
{
	if (GpuContext* context = GetGpuContext())
	{
		context->cullMode = mCullMode;
		context->fillMode = mFillMode;
	}
}

void RasterizerState::Clear()
{
	if (GpuContext* context = GetGpuContext())
	{
		context->cullMode = CullMode::Back;
		context->fillMode = FillMode::Solid;
	}
}
