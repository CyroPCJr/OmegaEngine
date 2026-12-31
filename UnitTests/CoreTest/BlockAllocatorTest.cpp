#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Core;

namespace
{
	// Exposes the reserved memory range
	class BlockAllocatorProbe final : public BlockAllocator
	{
	public:
		using BlockAllocator::BlockAllocator;

		const uint8_t* Begin() const { return static_cast<const uint8_t*>(mData); }
		const uint8_t* End() const { return Begin() + mBlockSize * mCapacity; }
	};
}

namespace CoreTest
{

	TEST(BlockAllocatorTest, OneBlockTest)
	{
		BlockAllocator blockAllocator(16, 1);
		void* ptr1 = blockAllocator.Allocate();
		ASSERT_NE(ptr1, nullptr);
		void* ptr2 = blockAllocator.Allocate();
		ASSERT_EQ(ptr2, nullptr);
	}

	TEST(BlockAllocatorTest, TwoBlockTest)
	{
		BlockAllocator blockAllocator(16, 2);
		void* ptr1 = blockAllocator.Allocate();
		ASSERT_NE(ptr1, nullptr);
		void* ptr2 = blockAllocator.Allocate();
		ASSERT_NE(ptr2, nullptr);
		void* ptr3 = blockAllocator.Allocate();
		ASSERT_EQ(ptr3, nullptr);
	}

	TEST(BlockAllocatorTest, FreeTest)
	{
		BlockAllocator blockAllocator(16, 1);
		void* ptr1 = blockAllocator.Allocate();
		ASSERT_NE(ptr1, nullptr);
		void* ptr2 = blockAllocator.Allocate();
		ASSERT_EQ(ptr2, nullptr);
		blockAllocator.Free(ptr1);
		ptr2 = blockAllocator.Allocate();
		ASSERT_NE(ptr2, nullptr);
		ASSERT_TRUE(ptr1 == ptr2);
	}

	TEST(BlockAllocatorTest, AllBlockTest)
	{
		BlockAllocator blockAllocator(16, 10);

		std::vector<void*> ptrs;
		for (int i = 0; i < 10; ++i)
		{
			ptrs.push_back(blockAllocator.Allocate());
		}

		for (auto ptr : ptrs)
		{
			ASSERT_NE(ptr, nullptr);
		}

		ASSERT_EQ(blockAllocator.Allocate(), nullptr);

		for (auto ptr : ptrs)
		{
			blockAllocator.Free(ptr);
		}
		ptrs.clear();

		for (int i = 0; i < 10; ++i)
		{
			ptrs.push_back(blockAllocator.Allocate());
		}

		for (auto ptr : ptrs)
		{
			ASSERT_NE(ptr, nullptr);
		}
	}

	TEST(BlockAllocatorTest, BlocksStayInsideReservedMemory)
	{
		constexpr size_t blockSize = 16;
		constexpr size_t capacity = 4;
		BlockAllocatorProbe blockAllocator(blockSize, capacity);

		for (size_t i = 0; i < capacity; ++i)
		{
			const auto* block = static_cast<const uint8_t*>(blockAllocator.Allocate());
			ASSERT_GE(block, blockAllocator.Begin());
			ASSERT_LE(block + blockSize, blockAllocator.End());
		}
	}

	TEST(BlockAllocatorTest, FreeReturnsTheSameBlock)
	{
		BlockAllocator blockAllocator(16, 3);
		void* first = blockAllocator.Allocate();
		void* second = blockAllocator.Allocate();
		void* third = blockAllocator.Allocate();

		blockAllocator.Free(second);
		ASSERT_EQ(blockAllocator.Allocate(), second);

		blockAllocator.Free(first);
		blockAllocator.Free(third);
		ASSERT_EQ(blockAllocator.Allocate(), third);
		ASSERT_EQ(blockAllocator.Allocate(), first);
		ASSERT_EQ(blockAllocator.Allocate(), nullptr);
	}
}
