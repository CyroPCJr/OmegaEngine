#pragma once

#include "Common.h"

namespace Omega::Graphics
{
	struct ShaderProgram;

	class PixelShader
	{
	public:

		PixelShader();
		~PixelShader();

		PixelShader(const PixelShader&) = delete;
		PixelShader& operator=(const PixelShader&) = delete;

		// Uses the version of the .fx file that the build converted. Returns false, and logs the reason, when it fails.
		bool Initialize(const std::filesystem::path& filePath, const char* shaderName = "PS");
		void Terminate();

		void Bind() const;
	private:
		std::unique_ptr<ShaderProgram> mProgram;
	};
}