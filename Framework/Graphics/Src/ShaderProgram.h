#pragma once

#include <SDL3/SDL_gpu.h>

namespace Omega::Graphics
{
	// One of the shaders that cmake/ConvertShader.cmake writes
	struct ShaderProgram
	{
		SDL_GPUShader* shader = nullptr;
		uint32_t textureCount = 0;
		std::vector<uint32_t> constantSlots; // the slot that each constant buffer has in the .fx file
		std::vector<uint32_t> storageSlots; // the same for the ones that are too large, which the .fx file declares as structured buffers
		uint32_t vertexFormat = 0; // the VE_ flags, only in vertex shaders
	};

	// Loads the converted version of a function of the .fx file. Returns null, and logs the reason, when it fails.
	std::unique_ptr<ShaderProgram> LoadShaderProgram(const std::filesystem::path& filePath, const char* shaderName, SDL_GPUShaderStage stage);
	void ReleaseShaderProgram(std::unique_ptr<ShaderProgram>& program);
}
