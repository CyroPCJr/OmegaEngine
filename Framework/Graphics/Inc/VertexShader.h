#pragma once

#include "Common.h"

namespace Omega::Graphics
{
	struct ShaderProgram;

	class VertexShader
	{
	public:
		VertexShader();
		~VertexShader();

		VertexShader(const VertexShader&) = delete;
		VertexShader& operator=(const VertexShader&) = delete;

		// Uses the version of the .fx file that the build converted. The input of the shader must have
		// all the elements of the vertex format. Returns false, and logs the reason, when it fails.
		bool Initialize(const std::filesystem::path& filePath, uint32_t vertexFormat);
		bool Initialize(const std::filesystem::path& filePath, const char* shaderName, uint32_t vertexFormat);
		void Terminate();

		void Bind();
	private:
		std::unique_ptr<ShaderProgram> mProgram;
	};
}