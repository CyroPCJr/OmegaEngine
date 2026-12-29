#pragma once

#include <Core/Inc/Core.h>
#include <Math/Inc/EngineMath.h>

#include <SDL3/SDL.h>

// A colored triangle on the left and a textured cube on the right, drawn with SDL GPU.
// It proves that the API works on macOS, Linux and Windows before Graphics is ported.
class GpuScene final
{
public:
	// The shader formats that the build converts for this system
	static SDL_GPUShaderFormat GetShaderFormats();

	~GpuScene();

	// colorFormat is the format of the textures that Render will draw to
	bool Initialize(SDL_GPUDevice* device, SDL_GPUTextureFormat colorFormat);
	void Terminate();

	bool Render(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target, uint32_t width, uint32_t height, float cubeAngle);

private:
	struct MeshBuffers
	{
		SDL_GPUBuffer* vertices = nullptr;
		SDL_GPUBuffer* indices = nullptr;
		uint32_t indexCount = 0;
	};

	SDL_GPUShader* LoadShader(const std::string& name, SDL_GPUShaderStage stage, uint32_t samplerCount, uint32_t uniformBufferCount);
	SDL_GPUGraphicsPipeline* CreatePipeline(const std::string& shaderName, uint32_t samplerCount, SDL_GPUTextureFormat colorFormat, uint32_t vertexSize, SDL_GPUVertexElementFormat secondAttribute);
	SDL_GPUBuffer* CreateBuffer(SDL_GPUBufferUsageFlags usage, const void* data, uint32_t size);
	bool CreateMeshes();
	bool CreateTexture();
	bool ResizeDepthTexture(uint32_t width, uint32_t height);
	void DrawMesh(SDL_GPUCommandBuffer* commands, SDL_GPURenderPass* pass, const MeshBuffers& mesh, const Omega::Math::Matrix4& transform) const;

	SDL_GPUDevice* mDevice = nullptr;
	SDL_GPUGraphicsPipeline* mColorPipeline = nullptr;
	SDL_GPUGraphicsPipeline* mTexturePipeline = nullptr;
	MeshBuffers mTriangle;
	MeshBuffers mCube;
	SDL_GPUTexture* mTexture = nullptr;
	SDL_GPUSampler* mSampler = nullptr;
	SDL_GPUTexture* mDepthTexture = nullptr;
	uint32_t mDepthWidth = 0;
	uint32_t mDepthHeight = 0;
};
