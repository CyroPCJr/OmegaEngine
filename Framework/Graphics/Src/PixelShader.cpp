#include "Precompiled.h"
#include "PixelShader.h"

#include "GpuContext.h"
#include "ShaderProgram.h"

using namespace Omega;
using namespace Omega::Graphics;

PixelShader::PixelShader() = default;

PixelShader::~PixelShader()
{
	OMEGAASSERT(mProgram == nullptr, "[PixelShader] Pixel shader not released.");
}

bool PixelShader::Initialize(const std::filesystem::path& filePath, const char* shaderName)
{
	ReleaseShaderProgram(mProgram);
	mProgram = LoadShaderProgram(filePath, shaderName, SDL_GPU_SHADERSTAGE_FRAGMENT);
	return mProgram != nullptr;
}

void PixelShader::Terminate()
{
	ReleaseShaderProgram(mProgram);
}

void PixelShader::Bind() const
{
	if (GpuContext* context = GetGpuContext())
	{
		context->pixelStage.program = mProgram.get();
	}
}
