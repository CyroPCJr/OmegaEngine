#pragma once

#include "Common.h"

namespace Omega::Graphics
{
	class ConstantBuffer
	{
	public:

		ConstantBuffer() = default;
		~ConstantBuffer();

		ConstantBuffer(const ConstantBuffer&) = delete;
		ConstantBuffer& operator=(const ConstantBuffer&) = delete;

		void Initialize(uint32_t size);
		void Terminate();
		void BindVS(uint32_t slot = 0) const;
		void BindPS(uint32_t slot = 0) const;
		// A draw uses the data of the last Update before it
		void Update(const void* data) const;

		std::span<const std::byte> GetData() const noexcept { return mData; }
	private:
		mutable std::vector<std::byte> mData;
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