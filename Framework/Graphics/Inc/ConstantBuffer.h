#pragma once

#include "Common.h"

struct SDL_GPUBuffer;
struct SDL_GPUTransferBuffer;

namespace Omega::Graphics
{
	class ConstantBuffer
	{
	public:
		static constexpr uint32_t MAX_UNIFORM_SIZE = 4096u; // the largest that SDL accepts in Vulkan

		ConstantBuffer() = default;
		~ConstantBuffer();

		ConstantBuffer(const ConstantBuffer&) = delete;
		ConstantBuffer& operator=(const ConstantBuffer&) = delete;

		// Above MAX_UNIFORM_SIZE, the shader must declare it as a structured buffer: see Standard.fx
		void Initialize(uint32_t size);
		void Terminate();
		void BindVS(uint32_t slot = 0) const;
		void BindPS(uint32_t slot = 0) const;
		// A draw uses the data of the last Update before it
		void Update(const void* data) const { Update(data, mSize); }
		// Sends only the first bytes. What comes after them becomes undefined, so the shader must not read it.
		void Update(const void* data, uint32_t size) const;

		// A small buffer has the data, and a large one has the storage
		std::span<const std::byte> GetData() const noexcept { return mData; }
		SDL_GPUBuffer* GetStorage() const noexcept { return mStorage; }

	private:
		mutable std::vector<std::byte> mData;
		SDL_GPUBuffer* mStorage = nullptr;
		SDL_GPUTransferBuffer* mTransferBuffer = nullptr;
		uint32_t mSize = 0;
	};

	template<class T>
	class TypedConstantBuffer : public ConstantBuffer
	{
	public:
		using DataType = T;

		void Initialize()
		{
			static_assert(sizeof(DataType) % 16 == 0,
				"[TypedConstantBuffer] data type is must be 16 byte aligned.");
			ConstantBuffer::Initialize(sizeof(DataType));
		}

		void Update(const DataType& data) const
		{
			ConstantBuffer::Update(&data);
		}

	};

}