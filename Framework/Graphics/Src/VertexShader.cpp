#include "Precompiled.h"
#include "VertexShader.h"

#include "GpuContext.h"
#include "ShaderProgram.h"

using namespace Omega::Graphics;

VertexShader::VertexShader() = default;

VertexShader::~VertexShader()
{
	OMEGAASSERT(mProgram == nullptr, "[VertexShader] VertexShader not released.");
}

bool VertexShader::Initialize(const std::filesystem::path& filePath, uint32_t vertexFormat)
{
	return Initialize(filePath, "VS", vertexFormat);
}

bool VertexShader::Initialize(const std::filesystem::path& filePath, const char* shaderName, uint32_t vertexFormat)
{
	ReleaseShaderProgram(mProgram);
	mProgram = LoadShaderProgram(filePath, shaderName, SDL_GPU_SHADERSTAGE_VERTEX);
	if (mProgram == nullptr)
	{
		return false;
	}
	mProgram->vertexFormat = vertexFormat;
	return true;
}

void VertexShader::Terminate()
{
	ReleaseShaderProgram(mProgram);
}

void VertexShader::Bind()
{
	if (GpuContext* context = GetGpuContext())
	{
		context->vertexStage.program = mProgram.get();
	}
}
