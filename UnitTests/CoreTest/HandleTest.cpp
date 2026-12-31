#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Core;

namespace
{
	class Foo
	{
	public:
		int a = 4;
	};
}

namespace CoreTest
{
	TEST(HandleTest, TestDefaultHandle)
	{
		Handle<Foo> handle;
		ASSERT_FALSE(handle.IsValid());
		ASSERT_EQ(handle.Get(), nullptr);

		HandlePool<Foo> fooPool(1);
		ASSERT_FALSE(fooPool.IsValid(handle));
	}

	TEST(HandleTest, TestPoolRegister)
	{
		HandlePool<Foo> fooPool(1);
		Foo obj;

		Handle<Foo> handle = fooPool.Register(&obj);
		ASSERT_TRUE(fooPool.IsValid(handle));
		ASSERT_TRUE(&obj == fooPool.Get(handle));
		fooPool.Flush();
	}

	TEST(HandleTest, TestHandleGet)
	{
		HandlePool<Foo> fooPool(1);
		Foo obj;

		Handle<Foo> handle = fooPool.Register(&obj);
		ASSERT_TRUE(handle.IsValid());
		ASSERT_TRUE(&obj == handle.Get());
		fooPool.Flush();
	}

	TEST(HandleTest, TestHandleInvalidate)
	{
		HandlePool<Foo> fooPool(1);
		Foo obj;

		Handle<Foo> handle = fooPool.Register(&obj);
		handle.Invalidate();

		ASSERT_FALSE(fooPool.IsValid(handle));
		ASSERT_EQ(fooPool.Get(handle), nullptr);
		ASSERT_FALSE(handle.IsValid());
		ASSERT_EQ(handle.Get(), nullptr);
		fooPool.Flush();
	}

	TEST(HandleTest, TestHandleCopyGet)
	{
		HandlePool<Foo> fooPool(1);
		Foo obj;

		Handle<Foo> handle1 = fooPool.Register(&obj);
		Handle<Foo> handle2 = handle1;

		ASSERT_TRUE(handle2.IsValid());
		ASSERT_TRUE(&obj == handle2.Get());
		fooPool.Flush();
	}

	TEST(HandleTest, TestHandleCopyInvalidate)
	{
		HandlePool<Foo> fooPool(1);
		Foo obj;

		Handle<Foo> handle1 = fooPool.Register(&obj);
		Handle<Foo> handle2 = handle1;
		handle1.Invalidate();

		ASSERT_TRUE(handle2.IsValid());
		ASSERT_TRUE(&obj == handle2.Get());
		fooPool.Flush();
	}

	TEST(HandleTest, TestPoolUnregister)
	{
		HandlePool<Foo> fooPool(1);
		Foo obj;

		Handle<Foo> handle1 = fooPool.Register(&obj);
		Handle<Foo> handle2 = handle1;

		fooPool.Unregister(handle1);

		ASSERT_FALSE(handle1.IsValid());
		ASSERT_EQ(handle1.Get(), nullptr);
		ASSERT_FALSE(handle2.IsValid());
		ASSERT_EQ(handle2.Get(), nullptr);
	}

	TEST(HandleTest, TestFlushFreesEverySlotOnce)
	{
		HandlePool<Foo> fooPool(3);
		std::array<Foo, 3> objs;

		const Handle<Foo> old = fooPool.Register(&objs[0]);
		fooPool.Flush();
		ASSERT_FALSE(old.IsValid());

		std::array<Handle<Foo>, 3> handles;
		for (size_t i = 0; i < objs.size(); ++i)
		{
			handles[i] = fooPool.Register(&objs[i]);
		}
		for (size_t i = 0; i < objs.size(); ++i)
		{
			ASSERT_EQ(handles[i].Get(), &objs[i]);
		}
		ASSERT_FALSE(old.IsValid());

		fooPool.Flush();
		for (const auto& handle : handles)
		{
			ASSERT_FALSE(handle.IsValid());
		}
	}
}
