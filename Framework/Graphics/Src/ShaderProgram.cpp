#include "Precompiled.h"
#include "ShaderProgram.h"

#include "GpuContext.h"

#include <SDL3/SDL.h>

#include <sstream>

using namespace Omega::Graphics;

std::unique_ptr<ShaderProgram> Omega::Graphics::LoadShaderProgram(const std::filesystem::path& filePath, const char* shaderName, SDL_GPUShaderStage stage)
{
	GpuContext* context = GetGpuContext();
	if (context == nullptr)
	{
		return nullptr;
	}

	const std::string path = std::string(SDL_GetBasePath()) + "Shaders/" + filePath.stem().string() + "." + shaderName;

	auto program = std::make_unique<ShaderProgram>();
	size_t textSize = 0;
	char* text = static_cast<char*>(SDL_LoadFile((path + ".txt").c_str(), &textSize));
	if (text == nullptr)
	{
		LogGpuError("Failed to load a shader");
		return nullptr;
	}
	std::istringstream lines(std::string(text, textSize));
	SDL_free(text);
	lines >> program->textureCount;
	std::string line;
	std::getline(lines, line); // the end of the first line
	for (std::vector<uint32_t>* slots : { &program->constantSlots, &program->storageSlots })
	{
		std::getline(lines, line);
		std::istringstream numbers(line);
		for (uint32_t slot = 0; numbers >> slot;)
		{
			slots->push_back(slot);
		}
	}

	SDL_GPUShaderCreateInfo info{};
	info.stage = stage;
	info.num_samplers = program->textureCount;
	info.num_storage_buffers = static_cast<Uint32>(program->storageSlots.size());
	info.num_uniform_buffers = static_cast<Uint32>(program->constantSlots.size());
	info.entrypoint = "main";

	const char* extension = ".spv";
	const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(context->GetDevice());
	if (formats & SDL_GPU_SHADERFORMAT_MSL)
	{
		info.format = SDL_GPU_SHADERFORMAT_MSL;
		info.entrypoint = "main0"; // Metal does not accept a function called main
		extension = ".msl";
	}
	else if (formats & SDL_GPU_SHADERFORMAT_DXBC)
	{
		info.format = SDL_GPU_SHADERFORMAT_DXBC;
		extension = ".dxbc";
	}
	else
	{
		info.format = SDL_GPU_SHADERFORMAT_SPIRV;
	}

	void* code = SDL_LoadFile((path + extension).c_str(), &info.code_size);
	if (code == nullptr)
	{
		LogGpuError("Failed to load a shader");
		return nullptr;
	}
	info.code = static_cast<const Uint8*>(code);
	program->shader = SDL_CreateGPUShader(context->GetDevice(), &info);
	SDL_free(code);
	if (program->shader == nullptr)
	{
		LogGpuError(path.c_str());
		return nullptr;
	}
	return program;
}

void Omega::Graphics::ReleaseShaderProgram(std::unique_ptr<ShaderProgram>& program)
{
	if (GpuContext* context = GetGpuContext(); context != nullptr && program != nullptr)
	{
		context->Release(program.get());
	}
	program.reset();
}
