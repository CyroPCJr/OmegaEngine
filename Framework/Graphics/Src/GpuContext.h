#pragma once

#include "BlendState.h"
#include "MeshBuffer.h"
#include "RasterizerState.h"

#include <SDL3/SDL_gpu.h>

#include <compare>

namespace Omega::Graphics
{
	class ConstantBuffer;
	struct ShaderProgram;

	// SDL calls failed with a reason that SDL_GetError() knows
	bool LogGpuError(const char* step);

	// Works like the immediate context of Direct3D 11: the Bind functions change a state that stays until
	// something else replaces it. SDL has no such state. It needs all of it at once, in a pipeline, so each
	// draw looks for the pipeline that matches the state and creates it the first time.
	class GpuContext final
	{
	public:
		static constexpr size_t SLOT_COUNT = 16;
		static constexpr uint32_t MAX_STORAGE_SIZE = 64u * 1024u; // of a constant buffer, the same as in Direct3D 11

		struct Stage
		{
			const ShaderProgram* program = nullptr;
			std::array<const ConstantBuffer*, SLOT_COUNT> constantBuffers{};
			std::array<SDL_GPUTexture*, SLOT_COUNT> textures{};
			std::array<SDL_GPUSampler*, SLOT_COUNT> samplers{};
		};

		struct Target
		{
			SDL_GPUTexture* color = nullptr;
			SDL_GPUTexture* depth = nullptr;
			SDL_GPUTextureFormat colorFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
		};

		struct Mesh
		{
			SDL_GPUBuffer* vertices = nullptr;
			SDL_GPUBuffer* indices = nullptr; // null to draw the vertices in order
			uint32_t vertexSize = 0;
			uint32_t first = 0;
			uint32_t count = 0; // of indices, or of vertices without them
			MeshBuffer::Topology topology = MeshBuffer::Topology::Triangles;
		};

		GpuContext() = default;
		~GpuContext();

		GpuContext(const GpuContext&) = delete;
		GpuContext& operator=(const GpuContext&) = delete;

		bool Initialize(SDL_GPUDevice* device);
		void Terminate();

		SDL_GPUDevice* GetDevice() const noexcept { return mDevice; }
		SDL_GPUTextureFormat GetDepthFormat() const noexcept { return mDepthFormat; }

		// Everything between BeginFrame and EndFrame goes to the GPU at once
		bool BeginFrame();
		bool EndFrame();

		// The following draws go to this target. With a color, it is cleared first, together with the depth.
		void SetTarget(const Target& target, const SDL_FColor* clearColor = nullptr);
		// The same, until PopTarget goes back to the target of before
		void PushTarget(const Target& target, const SDL_FColor& clearColor);
		void PopTarget();
		// Only for the current render pass, so until something changes the target or calls GetCommands
		void SetViewport(const SDL_GPUViewport& viewport);
		void Draw(const Mesh& mesh);

		// Ends the current render pass, so that the caller can record other work. The next draw starts a new one.
		SDL_GPUCommandBuffer* GetCommands();

		// The copies run before the whole frame, so they are allowed in the middle of a render pass.
		// With transfer, a buffer that the caller keeps, there is no need to create one each time.
		bool UploadBuffer(SDL_GPUBuffer* buffer, const void* data, uint32_t size, SDL_GPUTransferBuffer* transfer = nullptr);
		// For a constant buffer that does not fit in the uniforms. It starts with zeros.
		SDL_GPUBuffer* CreateStorage(uint32_t size);
		SDL_GPUTexture* CreateTexture(const void* rgbaPixels, uint32_t width, uint32_t height, bool mipmaps);

		// Release the object, and remove it from the state
		void Release(SDL_GPUTexture* texture);
		void Release(SDL_GPUSampler* sampler);
		void Release(const ShaderProgram* program);
		void Release(const ConstantBuffer* constantBuffer);

		Stage vertexStage;
		Stage pixelStage;
		BlendState::Mode blendMode = BlendState::Mode::Opaque;
		RasterizerState::CullMode cullMode = RasterizerState::CullMode::Back;
		RasterizerState::FillMode fillMode = RasterizerState::FillMode::Solid;
		bool useDepth = true; // both the test and the writing

	private:
		struct PipelineKey
		{
			const ShaderProgram* vertexProgram = nullptr;
			const ShaderProgram* pixelProgram = nullptr;
			SDL_GPUTextureFormat colorFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
			bool hasDepth = false;
			uint32_t vertexSize = 0;
			MeshBuffer::Topology topology{};
			BlendState::Mode blendMode{};
			RasterizerState::CullMode cullMode{};
			RasterizerState::FillMode fillMode{};
			bool useDepth = true;

			auto operator<=>(const PipelineKey&) const = default;
		};

		bool BeginPass();
		void EndPass();
		void BindStage(const Stage& stage, bool isVertex);
		SDL_GPUGraphicsPipeline* GetPipeline(const PipelineKey& key);
		SDL_GPUGraphicsPipeline* CreatePipeline(const PipelineKey& key) const;

		// All the copies go in one pass, because on Metal each pass has a cost of its own
		SDL_GPUCopyPass* GetUploadPass();
		void EndUploadPass();
		void SubmitUploads();

		SDL_GPUDevice* mDevice = nullptr;
		SDL_GPUTextureFormat mDepthFormat = SDL_GPU_TEXTUREFORMAT_INVALID;
		SDL_GPUCommandBuffer* mCommands = nullptr;
		SDL_GPUCommandBuffer* mUploadCommands = nullptr;
		SDL_GPUCopyPass* mUploadPass = nullptr;
		uint64_t mUploadSize = 0;
		SDL_GPURenderPass* mPass = nullptr;

		struct TargetState
		{
			Target target;
			SDL_FColor clearColor{};
			bool needsClear = false; // until the first draw, which clears it without another pass
		};
		TargetState mTarget;
		std::vector<TargetState> mPreviousTargets;

		// What Direct3D 11 does with an empty slot: textures are black, constants are zero, and samplers have a default
		SDL_GPUTexture* mEmptyTexture = nullptr;
		SDL_GPUBuffer* mEmptyStorage = nullptr;
		SDL_GPUSampler* mDefaultSampler = nullptr;

		std::map<PipelineKey, SDL_GPUGraphicsPipeline*> mPipelines;
	};

	// The context of the GraphicsSystem, or null when it is not initialized
	GpuContext* GetGpuContext();
}
