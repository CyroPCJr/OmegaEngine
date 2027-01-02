#include "Precompiled.h"
#include "GpuContext.h"

#include "ConstantBuffer.h"
#include "ShaderProgram.h"
#include "VertexTypes.h"

#include <SDL3/SDL.h>

#include <bit>
#include <cstring>

using namespace Omega::Graphics;

namespace
{
	// The frame sends the waiting copies when it ends. Above this size they go earlier, to free the memory.
	constexpr uint64_t MAX_WAITING_UPLOADS = 64ull * 1024ull * 1024ull;

	// For the constant buffers that nobody bound
	constexpr std::array<std::byte, 1024> EMPTY_CONSTANTS{};

	std::vector<SDL_GPUVertexAttribute> GetVertexLayout(uint32_t vertexFormat)
	{
		struct Element
		{
			uint32_t flag;
			SDL_GPUVertexElementFormat format;
			uint32_t size;
		};
		// The order of the members in VertexTypes.h
		constexpr Element elements[] =
		{
			{ VE_Position, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12 },
			{ VE_Color, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16 },
			{ VE_Normal, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12 },
			{ VE_Tangent, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 12 },
			{ VE_TextCoord, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, 8 },
			{ VE_BlendIndex, SDL_GPU_VERTEXELEMENTFORMAT_INT4, 16 },
			{ VE_BlendWeight, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16 }
		};

		std::vector<SDL_GPUVertexAttribute> layout;
		uint32_t offset = 0;
		for (const auto& [flag, format, size] : elements)
		{
			if (vertexFormat & flag)
			{
				layout.push_back({ static_cast<Uint32>(layout.size()), 0, format, offset });
				offset += size;
			}
		}
		return layout;
	}

	SDL_GPUColorTargetBlendState GetBlendState(BlendState::Mode mode)
	{
		SDL_GPUColorTargetBlendState state{};
		state.enable_blend = mode != BlendState::Mode::Opaque;
		state.color_blend_op = SDL_GPU_BLENDOP_ADD;
		state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
		switch (mode)
		{
		case BlendState::Mode::Opaque:
			state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
			state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
			break;
		case BlendState::Mode::AlphaBlending:
			state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
			state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
			break;
		case BlendState::Mode::AlphaPremultipled:
			state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
			state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
			break;
		case BlendState::Mode::Additive:
			state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
			state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
			break;
		}
		state.src_alpha_blendfactor = state.src_color_blendfactor;
		state.dst_alpha_blendfactor = state.dst_color_blendfactor;
		return state;
	}

	SDL_GPUCullMode GetCullMode(RasterizerState::CullMode mode)
	{
		switch (mode)
		{
		case RasterizerState::CullMode::Front: return SDL_GPU_CULLMODE_FRONT;
		case RasterizerState::CullMode::Back: return SDL_GPU_CULLMODE_BACK;
		case RasterizerState::CullMode::None: break;
		}
		return SDL_GPU_CULLMODE_NONE;
	}

	template<class Type>
	void Remove(std::array<Type*, GpuContext::SLOT_COUNT>& slots, const void* value)
	{
		std::replace_if(slots.begin(), slots.end(), [value](const Type* slot) { return slot == value; }, nullptr);
	}
}

bool Omega::Graphics::LogGpuError(const char* step)
{
	SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[Graphics] %s: %s", step, SDL_GetError());
	return false;
}

GpuContext::~GpuContext()
{
	OMEGAASSERT(mDevice == nullptr, "[GpuContext] Terminate() must be called to clean up!");
}

bool GpuContext::Initialize(SDL_GPUDevice* device)
{
	mDevice = device;

	// Every system has one of these two
	const bool has24Bits = SDL_GPUTextureSupportsFormat(device, SDL_GPU_TEXTUREFORMAT_D24_UNORM, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
	mDepthFormat = has24Bits ? SDL_GPU_TEXTUREFORMAT_D24_UNORM : SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

	SDL_GPUSamplerCreateInfo samplerInfo{};
	samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
	samplerInfo.mag_filter = SDL_GPU_FILTER_LINEAR;
	samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
	samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.max_lod = 1000.0f;
	mDefaultSampler = SDL_CreateGPUSampler(device, &samplerInfo);

	constexpr uint32_t pixel = 0;
	mEmptyTexture = CreateTexture(&pixel, 1, 1, false);
	mEmptyStorage = CreateStorage(MAX_STORAGE_SIZE);
	return mEmptyTexture != nullptr && mEmptyStorage != nullptr && (mDefaultSampler != nullptr || LogGpuError("Failed to create the default sampler"));
}

void GpuContext::Terminate()
{
	if (mDevice == nullptr)
	{
		return;
	}

	EndFrame();
	SubmitUploads();

	OMEGAASSERT(mPipelines.empty(), "[GpuContext] Some shaders were not released.");
	for (const auto& [key, pipeline] : mPipelines)
	{
		SDL_ReleaseGPUGraphicsPipeline(mDevice, pipeline);
	}
	mPipelines.clear();
	SDL_ReleaseGPUSampler(mDevice, std::exchange(mDefaultSampler, nullptr));
	SDL_ReleaseGPUTexture(mDevice, std::exchange(mEmptyTexture, nullptr));
	SDL_ReleaseGPUBuffer(mDevice, std::exchange(mEmptyStorage, nullptr));
	mDevice = nullptr;
}

bool GpuContext::BeginFrame()
{
	OMEGAASSERT(mCommands == nullptr, "[GpuContext] The last frame did not end.");
	mCommands = SDL_AcquireGPUCommandBuffer(mDevice);
	return mCommands != nullptr || LogGpuError("Failed to begin the frame");
}

bool GpuContext::EndFrame()
{
	if (mCommands == nullptr)
	{
		return false;
	}

	EndPass();
	mTarget = {};
	mPreviousTargets.clear();
	SubmitUploads();
	return SDL_SubmitGPUCommandBuffer(std::exchange(mCommands, nullptr)) || LogGpuError("Failed to draw the frame");
}

void GpuContext::SetTarget(const Target& target, const SDL_FColor* clearColor)
{
	EndPass();
	mTarget = { target, clearColor != nullptr ? *clearColor : SDL_FColor{}, clearColor != nullptr };
}

void GpuContext::PushTarget(const Target& target, const SDL_FColor& clearColor)
{
	// A target that still has to be cleared waits for its first draw after PopTarget. To clear it now, the GPU would
	// write all of it to the memory and read it back.
	mPreviousTargets.push_back(mTarget);
	mTarget.needsClear = false;
	SetTarget(target, &clearColor);
}

void GpuContext::PopTarget()
{
	OMEGAASSERT(!mPreviousTargets.empty(), "[GpuContext] There is no target to go back to.");
	if (mPreviousTargets.empty()) return;
	EndPass();
	mTarget = mPreviousTargets.back();
	mPreviousTargets.pop_back();
}

void GpuContext::SetViewport(const SDL_GPUViewport& viewport)
{
	if (BeginPass())
	{
		SDL_SetGPUViewport(mPass, &viewport);
	}
}

SDL_GPUCommandBuffer* GpuContext::GetCommands()
{
	EndPass();
	return mCommands;
}

bool GpuContext::BeginPass()
{
	if (mPass != nullptr)
	{
		return true;
	}
	if (mCommands == nullptr || mTarget.target.color == nullptr)
	{
		return false;
	}

	const SDL_GPULoadOp loadOp = mTarget.needsClear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;

	SDL_GPUColorTargetInfo color{};
	color.texture = mTarget.target.color;
	color.clear_color = mTarget.clearColor;
	color.load_op = loadOp;
	color.store_op = SDL_GPU_STOREOP_STORE;

	SDL_GPUDepthStencilTargetInfo depth{};
	depth.texture = mTarget.target.depth;
	depth.clear_depth = 1.0f;
	depth.load_op = loadOp;
	depth.store_op = SDL_GPU_STOREOP_STORE;
	depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
	depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

	mPass = SDL_BeginGPURenderPass(mCommands, &color, 1, mTarget.target.depth != nullptr ? &depth : nullptr);
	mTarget.needsClear = false;
	return mPass != nullptr || LogGpuError("Failed to begin a render pass");
}

void GpuContext::EndPass()
{
	// A target that nothing draws to still has to be cleared
	if (mTarget.needsClear)
	{
		BeginPass();
	}
	if (mPass != nullptr)
	{
		SDL_EndGPURenderPass(std::exchange(mPass, nullptr));
	}
}

void GpuContext::Draw(const Mesh& mesh)
{
	if (mesh.vertices == nullptr || mesh.count == 0 || vertexStage.program == nullptr || pixelStage.program == nullptr || !BeginPass())
	{
		return;
	}

	SDL_GPUGraphicsPipeline* pipeline = GetPipeline({ vertexStage.program, pixelStage.program, mTarget.target.colorFormat, mTarget.target.depth != nullptr,
		mesh.vertexSize, mesh.topology, blendMode, cullMode, fillMode, useDepth });
	if (pipeline == nullptr)
	{
		return;
	}
	SDL_BindGPUGraphicsPipeline(mPass, pipeline);
	BindStage(vertexStage, true);
	BindStage(pixelStage, false);

	const SDL_GPUBufferBinding vertices{ mesh.vertices, 0 };
	SDL_BindGPUVertexBuffers(mPass, 0, &vertices, 1);
	if (mesh.indices != nullptr)
	{
		const SDL_GPUBufferBinding indices{ mesh.indices, 0 };
		SDL_BindGPUIndexBuffer(mPass, &indices, SDL_GPU_INDEXELEMENTSIZE_32BIT);
		SDL_DrawGPUIndexedPrimitives(mPass, mesh.count, 1, mesh.first, 0, 0);
	}
	else
	{
		SDL_DrawGPUPrimitives(mPass, mesh.count, 1, mesh.first, 0);
	}
}

void GpuContext::BindStage(const Stage& stage, bool isVertex)
{
	const ShaderProgram& program = *stage.program;
	for (uint32_t i = 0; i < program.constantSlots.size(); ++i)
	{
		const ConstantBuffer* buffer = stage.constantBuffers[program.constantSlots[i]];
		OMEGAASSERT(buffer == nullptr || buffer->GetStorage() == nullptr, "[GpuContext] Constant buffer %u is too large for this shader.", program.constantSlots[i]);
		const std::span<const std::byte> data = buffer != nullptr && !buffer->GetData().empty() ? buffer->GetData() : EMPTY_CONSTANTS;
		const auto push = isVertex ? SDL_PushGPUVertexUniformData : SDL_PushGPUFragmentUniformData;
		push(mCommands, i, data.data(), static_cast<Uint32>(data.size()));
	}

	for (uint32_t i = 0; i < program.storageSlots.size(); ++i)
	{
		const ConstantBuffer* buffer = stage.constantBuffers[program.storageSlots[i]];
		SDL_GPUBuffer* storage = buffer != nullptr && buffer->GetStorage() != nullptr ? buffer->GetStorage() : mEmptyStorage;
		const auto bind = isVertex ? SDL_BindGPUVertexStorageBuffers : SDL_BindGPUFragmentStorageBuffers;
		bind(mPass, i, &storage, 1);
	}

	if (program.textureCount > 0)
	{
		std::array<SDL_GPUTextureSamplerBinding, SLOT_COUNT> bindings{};
		for (uint32_t i = 0; i < program.textureCount; ++i)
		{
			bindings[i].texture = stage.textures[i] != nullptr ? stage.textures[i] : mEmptyTexture;
			bindings[i].sampler = stage.samplers[i] != nullptr ? stage.samplers[i] : mDefaultSampler;
		}
		const auto bind = isVertex ? SDL_BindGPUVertexSamplers : SDL_BindGPUFragmentSamplers;
		bind(mPass, 0, bindings.data(), program.textureCount);
	}
}

SDL_GPUGraphicsPipeline* GpuContext::GetPipeline(const PipelineKey& key)
{
	// A pipeline that failed stays as null, to not try again in every frame
	const auto [iter, isNew] = mPipelines.try_emplace(key, nullptr);
	if (isNew)
	{
		iter->second = CreatePipeline(key);
	}
	return iter->second;
}

SDL_GPUGraphicsPipeline* GpuContext::CreatePipeline(const PipelineKey& key) const
{
	SDL_GPUVertexBufferDescription vertexBuffer{};
	vertexBuffer.pitch = key.vertexSize;
	vertexBuffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
	const std::vector<SDL_GPUVertexAttribute> attributes = GetVertexLayout(key.vertexProgram->vertexFormat);

	SDL_GPUColorTargetDescription colorTarget{};
	colorTarget.format = key.colorFormat;
	colorTarget.blend_state = GetBlendState(key.blendMode);

	SDL_GPUGraphicsPipelineCreateInfo info{};
	info.vertex_shader = key.vertexProgram->shader;
	info.fragment_shader = key.pixelProgram->shader;
	info.vertex_input_state = { &vertexBuffer, 1, attributes.data(), static_cast<Uint32>(attributes.size()) };
	info.primitive_type = key.topology == MeshBuffer::Topology::Lines ? SDL_GPU_PRIMITIVETYPE_LINELIST : SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
	info.rasterizer_state.fill_mode = key.fillMode == RasterizerState::FillMode::Solid ? SDL_GPU_FILLMODE_FILL : SDL_GPU_FILLMODE_LINE;
	info.rasterizer_state.cull_mode = GetCullMode(key.cullMode);
	// The remaining values are the defaults of Direct3D 11, which the engine never changed
	info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
	info.rasterizer_state.enable_depth_clip = true;
	info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
	info.depth_stencil_state.enable_depth_test = key.hasDepth && key.useDepth;
	info.depth_stencil_state.enable_depth_write = key.hasDepth && key.useDepth;
	info.target_info.color_target_descriptions = &colorTarget;
	info.target_info.num_color_targets = 1;
	info.target_info.depth_stencil_format = mDepthFormat;
	info.target_info.has_depth_stencil_target = key.hasDepth;

	SDL_GPUGraphicsPipeline* pipeline = SDL_CreateGPUGraphicsPipeline(mDevice, &info);
	if (pipeline == nullptr)
	{
		LogGpuError("Failed to create a pipeline");
	}
	return pipeline;
}

SDL_GPUCopyPass* GpuContext::GetUploadPass()
{
	if (mUploadCommands == nullptr)
	{
		mUploadCommands = SDL_AcquireGPUCommandBuffer(mDevice);
	}
	if (mUploadPass == nullptr && mUploadCommands != nullptr)
	{
		mUploadPass = SDL_BeginGPUCopyPass(mUploadCommands);
	}
	return mUploadPass;
}

void GpuContext::EndUploadPass()
{
	if (mUploadPass != nullptr)
	{
		SDL_EndGPUCopyPass(std::exchange(mUploadPass, nullptr));
	}
}

void GpuContext::SubmitUploads()
{
	mUploadSize = 0;
	EndUploadPass();
	if (mUploadCommands != nullptr && !SDL_SubmitGPUCommandBuffer(std::exchange(mUploadCommands, nullptr)))
	{
		LogGpuError("Failed to copy data to the GPU");
	}
}

bool GpuContext::UploadBuffer(SDL_GPUBuffer* buffer, const void* data, uint32_t size, SDL_GPUTransferBuffer* transfer)
{
	SDL_GPUTransferBuffer* temporary = nullptr;
	if (transfer == nullptr)
	{
		const SDL_GPUTransferBufferCreateInfo info{ SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size, 0 };
		temporary = transfer = SDL_CreateGPUTransferBuffer(mDevice, &info);
	}

	// Cycling gives a new copy of the buffer, so the draws already recorded keep the old data
	void* mapped = transfer != nullptr ? SDL_MapGPUTransferBuffer(mDevice, transfer, true) : nullptr;
	SDL_GPUCopyPass* copy = mapped != nullptr ? GetUploadPass() : nullptr;
	if (mapped != nullptr)
	{
		std::memcpy(mapped, data, size);
		SDL_UnmapGPUTransferBuffer(mDevice, transfer);
	}
	if (copy != nullptr)
	{
		const SDL_GPUTransferBufferLocation source{ transfer, 0 };
		const SDL_GPUBufferRegion destination{ buffer, 0, size };
		SDL_UploadToGPUBuffer(copy, &source, &destination, true);
	}
	SDL_ReleaseGPUTransferBuffer(mDevice, temporary);

	mUploadSize += size;
	if (mUploadSize > MAX_WAITING_UPLOADS)
	{
		SubmitUploads();
	}
	return copy != nullptr || LogGpuError("Failed to fill a buffer");
}

SDL_GPUBuffer* GpuContext::CreateStorage(uint32_t size)
{
	const SDL_GPUBufferCreateInfo info{ SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, size, 0 };
	SDL_GPUBuffer* buffer = SDL_CreateGPUBuffer(mDevice, &info);
	if (buffer == nullptr)
	{
		LogGpuError("Failed to create a buffer");
		return nullptr;
	}
	UploadBuffer(buffer, std::vector<std::byte>(size).data(), size);
	return buffer;
}

SDL_GPUTexture* GpuContext::CreateTexture(const void* rgbaPixels, uint32_t width, uint32_t height, bool mipmaps)
{
	const uint32_t size = width * height * 4;

	SDL_GPUTextureCreateInfo info{};
	info.type = SDL_GPU_TEXTURETYPE_2D;
	info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
	info.width = width;
	info.height = height;
	info.layer_count_or_depth = 1;
	info.num_levels = 1;
	if (mipmaps)
	{
		info.usage |= SDL_GPU_TEXTUREUSAGE_COLOR_TARGET; // SDL draws the smaller levels
		info.num_levels = static_cast<Uint32>(std::bit_width(std::max(width, height)));
	}
	SDL_GPUTexture* texture = SDL_CreateGPUTexture(mDevice, &info);

	const SDL_GPUTransferBufferCreateInfo transferInfo{ SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size, 0 };
	SDL_GPUTransferBuffer* transfer = texture != nullptr ? SDL_CreateGPUTransferBuffer(mDevice, &transferInfo) : nullptr;
	void* mapped = transfer != nullptr ? SDL_MapGPUTransferBuffer(mDevice, transfer, false) : nullptr;
	SDL_GPUCopyPass* copy = mapped != nullptr ? GetUploadPass() : nullptr;
	if (mapped != nullptr)
	{
		std::memcpy(mapped, rgbaPixels, size);
		SDL_UnmapGPUTransferBuffer(mDevice, transfer);
	}
	if (copy != nullptr)
	{
		SDL_GPUTextureTransferInfo source{};
		source.transfer_buffer = transfer;
		SDL_GPUTextureRegion destination{};
		destination.texture = texture;
		destination.w = width;
		destination.h = height;
		destination.d = 1;
		SDL_UploadToGPUTexture(copy, &source, &destination, false);
		if (info.num_levels > 1)
		{
			EndUploadPass(); // a pass cannot be inside of another one
			SDL_GenerateMipmapsForGPUTexture(mUploadCommands, texture);
		}
	}
	SDL_ReleaseGPUTransferBuffer(mDevice, transfer);

	mUploadSize += size;
	if (mUploadSize > MAX_WAITING_UPLOADS)
	{
		SubmitUploads();
	}
	if (copy == nullptr)
	{
		LogGpuError("Failed to create a texture");
		SDL_ReleaseGPUTexture(mDevice, texture);
		return nullptr;
	}
	return texture;
}

void GpuContext::Release(SDL_GPUTexture* texture)
{
	Remove(vertexStage.textures, texture);
	Remove(pixelStage.textures, texture);
	SDL_ReleaseGPUTexture(mDevice, texture);
}

void GpuContext::Release(SDL_GPUSampler* sampler)
{
	Remove(vertexStage.samplers, sampler);
	Remove(pixelStage.samplers, sampler);
	SDL_ReleaseGPUSampler(mDevice, sampler);
}

void GpuContext::Release(const ShaderProgram* program)
{
	for (Stage* stage : { &vertexStage, &pixelStage })
	{
		if (stage->program == program)
		{
			stage->program = nullptr;
		}
	}

	std::erase_if(mPipelines, [this, program](const auto& item)
	{
		const auto& [key, pipeline] = item;
		if (key.vertexProgram != program && key.pixelProgram != program)
		{
			return false;
		}
		SDL_ReleaseGPUGraphicsPipeline(mDevice, pipeline);
		return true;
	});
	SDL_ReleaseGPUShader(mDevice, program->shader);
}

void GpuContext::Release(const ConstantBuffer* constantBuffer)
{
	Remove(vertexStage.constantBuffers, constantBuffer);
	Remove(pixelStage.constantBuffers, constantBuffer);
}
