#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Core;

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

}
