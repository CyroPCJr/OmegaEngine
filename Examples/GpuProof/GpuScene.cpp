#include "GpuScene.h"

#include <Graphics/Inc/MeshBuilder.h>

#include <cmath>
#include <cstring>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	constexpr SDL_GPUTextureFormat DEPTH_FORMAT = SDL_GPU_TEXTUREFORMAT_D16_UNORM;

	bool Fail(const char* step)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[GpuScene] %s: %s", step, SDL_GetError());
		return false;
	}

	// The same matrix as Graphics::Camera, which still depends on the Direct3D 11 GraphicsSystem
	Matrix4 Perspective(float fov, float aspectRatio, float nearPlane, float farPlane)
	{
		const float h = 1.0f / std::tan(fov * 0.5f);
		const float w = h / aspectRatio;
		const float d = farPlane / (farPlane - nearPlane);
		return
		{ { {
			w,    0.0f, 0.0f,           0.0f,
			0.0f, h,    0.0f,           0.0f,
			0.0f, 0.0f, d,              1.0f,
			0.0f, 0.0f, -nearPlane * d, 0.0f
		} } };
	}
}

SDL_GPUShaderFormat GpuScene::GetShaderFormats()
{
	SDL_GPUShaderFormat formats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL;
#if defined(_WIN32)
	formats |= SDL_GPU_SHADERFORMAT_DXBC;
#endif
	return formats;
}

GpuScene::~GpuScene()
{
	OMEGAASSERT(mDevice == nullptr, "[GpuScene] Terminate() must be called to clean up!");
}

bool GpuScene::Initialize(SDL_GPUDevice* device, SDL_GPUTextureFormat colorFormat)
{
	OMEGAASSERT(mDevice == nullptr, "[GpuScene] Scene already initialized!");
	mDevice = device;

	mColorPipeline = CreatePipeline("DoTransform", 0, colorFormat, sizeof(VertexPC), SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4);
	mTexturePipeline = CreatePipeline("DoTexturing", 1, colorFormat, sizeof(VertexPX), SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2);
	if (mColorPipeline == nullptr || mTexturePipeline == nullptr || !CreateMeshes() || !CreateTexture())
	{
		Terminate();
		return false;
	}
	return true;
}

void GpuScene::Terminate()
{
	if (mDevice == nullptr)
	{
		return;
	}

	// SDL ignores null objects, and waits for the GPU before it frees the others
	SDL_ReleaseGPUTexture(mDevice, std::exchange(mDepthTexture, nullptr));
	SDL_ReleaseGPUSampler(mDevice, std::exchange(mSampler, nullptr));
	SDL_ReleaseGPUTexture(mDevice, std::exchange(mTexture, nullptr));
	for (MeshBuffers* mesh : { &mCube, &mTriangle })
	{
		SDL_ReleaseGPUBuffer(mDevice, mesh->indices);
		SDL_ReleaseGPUBuffer(mDevice, mesh->vertices);
		*mesh = {};
	}
	SDL_ReleaseGPUGraphicsPipeline(mDevice, std::exchange(mTexturePipeline, nullptr));
	SDL_ReleaseGPUGraphicsPipeline(mDevice, std::exchange(mColorPipeline, nullptr));
	mDepthWidth = 0;
	mDepthHeight = 0;
	mDevice = nullptr;
}

bool GpuScene::Render(SDL_GPUCommandBuffer* commands, SDL_GPUTexture* target, uint32_t width, uint32_t height, float cubeAngle)
{
	OMEGAASSERT(mDevice != nullptr, "[GpuScene] Scene not initialized.");
	if (!ResizeDepthTexture(width, height))
	{
		return false;
	}

	SDL_GPUColorTargetInfo color{};
	color.texture = target;
	color.clear_color = { 0.1f, 0.1f, 0.15f, 1.0f };
	color.load_op = SDL_GPU_LOADOP_CLEAR;
	color.store_op = SDL_GPU_STOREOP_STORE;

	SDL_GPUDepthStencilTargetInfo depth{};
	depth.texture = mDepthTexture;
	depth.clear_depth = 1.0f;
	depth.load_op = SDL_GPU_LOADOP_CLEAR;
	depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
	depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
	depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
	depth.cycle = true;

	SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &color, 1, &depth);
	if (pass == nullptr)
	{
		return Fail("Failed to begin the render pass");
	}

	const float aspectRatio = static_cast<float>(width) / static_cast<float>(height);
	const Matrix4 projection = Perspective(60.0f * Constants::DegToRad, aspectRatio, 0.1f, 100.0f);

	SDL_BindGPUGraphicsPipeline(pass, mColorPipeline);
	DrawMesh(commands, pass, mTriangle, Matrix4::Translation({ -2.0f, 0.0f, 6.0f }) * projection);

	SDL_BindGPUGraphicsPipeline(pass, mTexturePipeline);
	const SDL_GPUTextureSamplerBinding texture{ mTexture, mSampler };
	SDL_BindGPUFragmentSamplers(pass, 0, &texture, 1);
	Matrix4 cubeWorld = Matrix4::RotationY(cubeAngle) * Matrix4::RotationX(-0.5f * cubeAngle) * Matrix4::Translation({ 2.0f, 0.0f, 6.0f });
	DrawMesh(commands, pass, mCube, cubeWorld * projection);

	SDL_EndGPURenderPass(pass);
	return true;
}

void GpuScene::DrawMesh(SDL_GPUCommandBuffer* commands, SDL_GPURenderPass* pass, const MeshBuffers& mesh, const Matrix4& transform) const
{
	// HLSL reads the matrices by column
	const Matrix4 transposed = Transpose(transform);
	SDL_PushGPUVertexUniformData(commands, 0, &transposed, sizeof(transposed));

	const SDL_GPUBufferBinding vertices{ mesh.vertices, 0 };
	const SDL_GPUBufferBinding indices{ mesh.indices, 0 };
	SDL_BindGPUVertexBuffers(pass, 0, &vertices, 1);
	SDL_BindGPUIndexBuffer(pass, &indices, SDL_GPU_INDEXELEMENTSIZE_32BIT);
	SDL_DrawGPUIndexedPrimitives(pass, mesh.indexCount, 1, 0, 0, 0);
}

SDL_GPUShader* GpuScene::LoadShader(const std::string& name, SDL_GPUShaderStage stage, uint32_t samplerCount, uint32_t uniformBufferCount)
{
	SDL_GPUShaderCreateInfo info{};
	info.stage = stage;
	info.num_samplers = samplerCount;
	info.num_uniform_buffers = uniformBufferCount;
	info.entrypoint = "main";

	std::string path = SDL_GetBasePath();
	path += "Shaders/" + name + (stage == SDL_GPU_SHADERSTAGE_VERTEX ? ".vert" : ".frag");

	const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(mDevice) & GetShaderFormats();
	if (formats & SDL_GPU_SHADERFORMAT_MSL)
	{
		info.format = SDL_GPU_SHADERFORMAT_MSL;
		info.entrypoint = "main0"; // Metal does not accept a function called main
		path += ".msl";
	}
	else if (formats & SDL_GPU_SHADERFORMAT_DXBC)
	{
		info.format = SDL_GPU_SHADERFORMAT_DXBC;
		info.entrypoint = stage == SDL_GPU_SHADERSTAGE_VERTEX ? "VS" : "PS";
		path += ".dxbc";
	}
	else
	{
		info.format = SDL_GPU_SHADERFORMAT_SPIRV;
		path += ".spv";
	}

	void* code = SDL_LoadFile(path.c_str(), &info.code_size);
	if (code == nullptr)
	{
		Fail("Failed to load a shader");
		return nullptr;
	}
	info.code = static_cast<const Uint8*>(code);

	SDL_GPUShader* shader = SDL_CreateGPUShader(mDevice, &info);
	SDL_free(code);
	if (shader == nullptr)
	{
		Fail("Failed to create a shader");
	}
	return shader;
}

SDL_GPUGraphicsPipeline* GpuScene::CreatePipeline(const std::string& shaderName, uint32_t samplerCount, SDL_GPUTextureFormat colorFormat, uint32_t vertexSize, SDL_GPUVertexElementFormat secondAttribute)
{
	SDL_GPUShader* vertexShader = LoadShader(shaderName, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
	SDL_GPUShader* fragmentShader = LoadShader(shaderName, SDL_GPU_SHADERSTAGE_FRAGMENT, samplerCount, 0);

	SDL_GPUGraphicsPipeline* pipeline = nullptr;
	if (vertexShader != nullptr && fragmentShader != nullptr)
	{
		SDL_GPUVertexBufferDescription vertexBuffer{};
		vertexBuffer.pitch = vertexSize;
		vertexBuffer.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

		// Every vertex has the position first
		const SDL_GPUVertexAttribute attributes[] =
		{
			{ 0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, 0 },
			{ 1, 0, secondAttribute, sizeof(Vector3) }
		};

		SDL_GPUColorTargetDescription colorTarget{};
		colorTarget.format = colorFormat;

		SDL_GPUGraphicsPipelineCreateInfo info{};
		info.vertex_shader = vertexShader;
		info.fragment_shader = fragmentShader;
		info.vertex_input_state = { &vertexBuffer, 1, attributes, static_cast<Uint32>(std::size(attributes)) };
		info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
		// The same defaults as Direct3D 11, which the meshes of the engine expect
		info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
		info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_BACK;
		info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
		info.rasterizer_state.enable_depth_clip = true;
		info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
		info.depth_stencil_state.enable_depth_test = true;
		info.depth_stencil_state.enable_depth_write = true;
		info.target_info.color_target_descriptions = &colorTarget;
		info.target_info.num_color_targets = 1;
		info.target_info.depth_stencil_format = DEPTH_FORMAT;
		info.target_info.has_depth_stencil_target = true;

		pipeline = SDL_CreateGPUGraphicsPipeline(mDevice, &info);
		if (pipeline == nullptr)
		{
			Fail("Failed to create a pipeline");
		}
	}

	// The pipeline keeps what it needs from the shaders
	SDL_ReleaseGPUShader(mDevice, fragmentShader);
	SDL_ReleaseGPUShader(mDevice, vertexShader);
	return pipeline;
}

SDL_GPUBuffer* GpuScene::CreateBuffer(SDL_GPUBufferUsageFlags usage, const void* data, uint32_t size)
{
	const SDL_GPUBufferCreateInfo bufferInfo{ usage, size, 0 };
	const SDL_GPUTransferBufferCreateInfo transferInfo{ SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, size, 0 };
	SDL_GPUBuffer* buffer = SDL_CreateGPUBuffer(mDevice, &bufferInfo);
	SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(mDevice, &transferInfo);
	void* mapped = transfer != nullptr ? SDL_MapGPUTransferBuffer(mDevice, transfer, false) : nullptr;
	SDL_GPUCommandBuffer* commands = buffer != nullptr && mapped != nullptr ? SDL_AcquireGPUCommandBuffer(mDevice) : nullptr;

	bool uploaded = false;
	if (commands != nullptr)
	{
		std::memcpy(mapped, data, size);
		SDL_UnmapGPUTransferBuffer(mDevice, transfer);

		SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
		const SDL_GPUTransferBufferLocation source{ transfer, 0 };
		const SDL_GPUBufferRegion destination{ buffer, 0, size };
		SDL_UploadToGPUBuffer(copy, &source, &destination, false);
		SDL_EndGPUCopyPass(copy);
		uploaded = SDL_SubmitGPUCommandBuffer(commands);
	}
	SDL_ReleaseGPUTransferBuffer(mDevice, transfer);

	if (!uploaded)
	{
		Fail("Failed to create a buffer");
		SDL_ReleaseGPUBuffer(mDevice, buffer);
		return nullptr;
	}
	return buffer;
}

bool GpuScene::CreateMeshes()
{
	const VertexPC triangle[] =
	{
		{ { 0.0f, 1.0f, 0.0f }, Colors::Red },
		{ { 1.0f, -1.0f, 0.0f }, Colors::Lime },
		{ { -1.0f, -1.0f, 0.0f }, Colors::Blue }
	};
	const uint32_t triangleIndices[] = { 0, 1, 2 };
	mTriangle.vertices = CreateBuffer(SDL_GPU_BUFFERUSAGE_VERTEX, triangle, sizeof(triangle));
	mTriangle.indices = CreateBuffer(SDL_GPU_BUFFERUSAGE_INDEX, triangleIndices, sizeof(triangleIndices));
	mTriangle.indexCount = static_cast<uint32_t>(std::size(triangleIndices));

	const MeshPX cube = MeshBuilder::CreateCubePX();
	mCube.vertices = CreateBuffer(SDL_GPU_BUFFERUSAGE_VERTEX, cube.vertices.data(), static_cast<uint32_t>(cube.vertices.size() * sizeof(VertexPX)));
	mCube.indices = CreateBuffer(SDL_GPU_BUFFERUSAGE_INDEX, cube.indices.data(), static_cast<uint32_t>(cube.indices.size() * sizeof(uint32_t)));
	mCube.indexCount = static_cast<uint32_t>(cube.indices.size());

	return mTriangle.vertices != nullptr && mTriangle.indices != nullptr && mCube.vertices != nullptr && mCube.indices != nullptr;
}

bool GpuScene::CreateTexture()
{
	const std::string path = std::string(SDL_GetBasePath()) + "../../Assets/Images/Sprites/flower.png";
	SDL_Surface* file = SDL_LoadPNG(path.c_str());
	if (file == nullptr)
	{
		return Fail("Failed to load the image");
	}
	SDL_Surface* image = SDL_ConvertSurface(file, SDL_PIXELFORMAT_RGBA32);
	SDL_DestroySurface(file);
	if (image == nullptr)
	{
		return Fail("Failed to convert the image");
	}

	const uint32_t width = static_cast<uint32_t>(image->w);
	const uint32_t height = static_cast<uint32_t>(image->h);
	const uint32_t rowSize = width * 4;

	SDL_GPUTextureCreateInfo textureInfo{};
	textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
	textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
	textureInfo.width = width;
	textureInfo.height = height;
	textureInfo.layer_count_or_depth = 1;
	textureInfo.num_levels = 1;
	mTexture = SDL_CreateGPUTexture(mDevice, &textureInfo);

	SDL_GPUSamplerCreateInfo samplerInfo{};
	samplerInfo.min_filter = SDL_GPU_FILTER_LINEAR;
	samplerInfo.mag_filter = SDL_GPU_FILTER_NEAREST; // the image has only 32x32 pixels
	samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
	mSampler = SDL_CreateGPUSampler(mDevice, &samplerInfo);

	const SDL_GPUTransferBufferCreateInfo transferInfo{ SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, rowSize * height, 0 };
	SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(mDevice, &transferInfo);
	auto* mapped = transfer != nullptr ? static_cast<Uint8*>(SDL_MapGPUTransferBuffer(mDevice, transfer, false)) : nullptr;
	SDL_GPUCommandBuffer* commands = mTexture != nullptr && mSampler != nullptr && mapped != nullptr ? SDL_AcquireGPUCommandBuffer(mDevice) : nullptr;

	bool uploaded = false;
	if (commands != nullptr)
	{
		for (uint32_t row = 0; row < height; ++row)
		{
			std::memcpy(mapped + row * rowSize, static_cast<const Uint8*>(image->pixels) + row * static_cast<size_t>(image->pitch), rowSize);
		}
		SDL_UnmapGPUTransferBuffer(mDevice, transfer);

		SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(commands);
		SDL_GPUTextureTransferInfo source{};
		source.transfer_buffer = transfer;
		SDL_GPUTextureRegion destination{};
		destination.texture = mTexture;
		destination.w = width;
		destination.h = height;
		destination.d = 1;
		SDL_UploadToGPUTexture(copy, &source, &destination, false);
		SDL_EndGPUCopyPass(copy);
		uploaded = SDL_SubmitGPUCommandBuffer(commands);
	}
	SDL_ReleaseGPUTransferBuffer(mDevice, transfer);
	SDL_DestroySurface(image);
	return uploaded || Fail("Failed to create the texture");
}

bool GpuScene::ResizeDepthTexture(uint32_t width, uint32_t height)
{
	if (mDepthTexture != nullptr && mDepthWidth == width && mDepthHeight == height)
	{
		return true;
	}
	SDL_ReleaseGPUTexture(mDevice, mDepthTexture);

	SDL_GPUTextureCreateInfo info{};
	info.type = SDL_GPU_TEXTURETYPE_2D;
	info.format = DEPTH_FORMAT;
	info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
	info.width = width;
	info.height = height;
	info.layer_count_or_depth = 1;
	info.num_levels = 1;
	mDepthTexture = SDL_CreateGPUTexture(mDevice, &info);
	mDepthWidth = width;
	mDepthHeight = height;
	return mDepthTexture != nullptr || Fail("Failed to create the depth texture");
}
