#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Core;

namespace
{
	class Bar // Used to verify the correct constructor being called
	{
	public:
		static inline int counter = 0;
		Bar() { counter = 0; };
		Bar(const Bar&) { counter = 1; };
		Bar(Bar&&) noexcept { counter = 2; };
	};

	class Foo
	{
	public:
		static inline int destroyed = 0;
		int a, b;
		Foo() : a(42), b(7) {};
		Foo(int i, int j) : a(i), b(j) {}
		Foo(Bar) : a(12), b(34) {}
		Foo(std::string) : a(12), b(34) {}
		~Foo() { ++destroyed; }
	};
}

namespace CoreTest
{
	TEST(TypedAllocatorTest, TestNew)
	{
		// Run some logic, if bar is moved
		TypedAllocator<Foo> typedAllocator(1);
		Foo* ptr = typedAllocator.New();
		ASSERT_NE(ptr, nullptr);
		ASSERT_TRUE(ptr->a == 42);
		ASSERT_TRUE(ptr->b == 7);

		Foo* ptr2 = typedAllocator.New();
		ASSERT_EQ(ptr2, nullptr);
	}

	TEST(TypedAllocatorTest, TestOverloadedNew)
	{
		TypedAllocator<Foo> typedAllocator(1);
		Foo* ptr = typedAllocator.New(36, 48);
		ASSERT_NE(ptr, nullptr);
		ASSERT_EQ(ptr->a, 36);
		ASSERT_EQ(ptr->b, 48);

		Foo* ptr2 = typedAllocator.New();
		ASSERT_EQ(ptr2, nullptr);
	}

	TEST(TypedAllocatorTest, TestForwardingNew)
	{
		TypedAllocator<Foo> typedAllocator(1);
		Foo* ptr = typedAllocator.New(Bar());
		ASSERT_NE(ptr, nullptr);
		ASSERT_EQ(Bar::counter, 2);
	}

	TEST(TypedAllocatorTest, TestDelete)
	{
		// Run some logic, if bar is moved
		TypedAllocator<Foo> typedAllocator(1);
		Foo* ptr = typedAllocator.New();
		ASSERT_NE(ptr, nullptr);

		// Reading the object after Delete is undefined behavior, so count destructor calls instead
		Foo::destroyed = 0;
		typedAllocator.Delete(ptr);
		ASSERT_EQ(Foo::destroyed, 1);
	}

	TEST(TypedAllocatorTest, TestRecycling)
	{
		TypedAllocator<Foo> typedAllocator(1);
		Foo* ptr = typedAllocator.New();
		ASSERT_NE(ptr, nullptr);

		typedAllocator.Delete(ptr);

		Foo* ptr2 = typedAllocator.New();
		ASSERT_NE(ptr2, nullptr);
		ASSERT_TRUE(ptr == ptr2);
	}

}
