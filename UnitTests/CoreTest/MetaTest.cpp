#include "pch.h"
#include <gtest/gtest.h>

using namespace Omega::Core;

class Car
{
public:
	META_CLASS_DECLARE
public:
	virtual ~Car() noexcept = default;
	void Move() noexcept { mPosition += 1.0f; }
protected:
	float mPosition{ 0.0f };
	bool mAutomatic{ true };
private:
	char mPadding[3]{};
};

class Tesla final : public Car
{
public:
	META_CLASS_DECLARE
		void Move() { mPosition += 10.f; }
private:
	bool mGPS{ true };
	char mPadding[3]{};
};

META_CLASS_BEGIN(Car)
META_FIELD_BEGIN
META_FIELD(mPosition, "Position")
META_FIELD(mAutomatic, "Automatic")
META_FIELD_END
META_CLASS_END

META_DERIVED_BEGIN(Tesla, Car)
META_FIELD_BEGIN
META_FIELD(mGPS, "GPS")
META_FIELD_END
META_CLASS_END

namespace CoreTest
{

	using namespace std::literals::string_view_literals;

	TEST(MetaTest, TestMetaType)
	{
		auto intType = Meta::GetMetaType<int>();
		ASSERT_TRUE(intType->GetCategory() == Meta::MetaType::Category::Primitive);
		ASSERT_STREQ(intType->GetName().c_str(), "Integer");
		ASSERT_EQ(intType->GetSize(), sizeof(int));
	}

	TEST(MetaTest, TestMetaPointer)
	{
		float* floatPtr = nullptr;

		auto metaType = Meta::GetMetaType<float*>();
		ASSERT_TRUE(metaType->GetCategory() == Meta::MetaType::Category::Pointer);
		ASSERT_STREQ(metaType->GetName().c_str(), "Pointer");
		ASSERT_EQ(metaType->GetSize(), sizeof(float*));

		auto metaPointer = metaType->AsMetaPointer();
		ASSERT_TRUE(metaPointer->GetPointerType() == Meta::GetMetaType<float>());
	}

	TEST(MetaTest, TestMetaArray)
	{
		using FloatVec = std::vector<float>;

		auto metaType = Meta::GetMetaType<FloatVec>();
		ASSERT_TRUE(metaType->GetCategory() == Meta::MetaType::Category::Array);
		ASSERT_STREQ(metaType->GetName().c_str(), "Array");
		ASSERT_EQ(metaType->GetSize(), sizeof(FloatVec));

		auto metaArray = metaType->AsMetaArray();
		ASSERT_TRUE(metaArray->GetElementType() == Meta::GetMetaType<float>());
	}

	TEST(MetaTest, TestMetaClass)
	{
		auto metaType = Meta::GetMetaType<Car>();
		ASSERT_TRUE(metaType->GetCategory() == Meta::MetaType::Category::Class);
		ASSERT_STREQ(metaType->GetName().c_str(), "Car");
		ASSERT_EQ(metaType->GetSize(), sizeof(Car));

		auto metaClass = Car::StaticGetMetaClass();
		ASSERT_TRUE(metaClass == metaType->AsMetaClass());
		ASSERT_EQ(metaClass->GetParent(), nullptr);
		ASSERT_TRUE(metaClass->GetFieldCount() == 2);

		auto metaField0 = metaClass->GetField(0);
		ASSERT_TRUE(metaField0->GetMetaType() == Meta::GetMetaType<float>());
		ASSERT_STREQ(metaField0->GetName().c_str(), "Position");
		ASSERT_TRUE(metaField0 == metaClass->FindField("Position"sv));

		auto metaField1 = metaClass->GetField(1);
		ASSERT_TRUE(metaField1->GetMetaType() == Meta::GetMetaType<bool>());
		ASSERT_STREQ(metaField1->GetName().c_str(), "Automatic");
		ASSERT_TRUE(metaField1 == metaClass->FindField("Automatic"sv));
	}

	TEST(MetaTest, TestMetaDerived)
	{
		auto metaClass = Tesla::StaticGetMetaClass();
		ASSERT_TRUE(metaClass->GetParent() == Car::StaticGetMetaClass());
		ASSERT_TRUE(metaClass->GetFieldCount() == 3);

		auto metaField0 = metaClass->GetField(0);
		ASSERT_TRUE(metaField0->GetMetaType() == Meta::GetMetaType<float>());
		std::string s{ "Position" };
		ASSERT_EQ(metaField0->GetName(), s);
		ASSERT_TRUE(metaField0 == metaClass->FindField(s));

		auto metaField1 = metaClass->GetField(1);
		s = "Automatic";
		ASSERT_TRUE(metaField1->GetMetaType() == Meta::GetMetaType<bool>());
		ASSERT_EQ(metaField1->GetName(), s);
		ASSERT_TRUE(metaField1 == metaClass->FindField(s));

		auto metaField2 = metaClass->GetField(2);
		s = "GPS";
		ASSERT_TRUE(metaField2->GetMetaType() == Meta::GetMetaType<bool>());
		ASSERT_EQ(metaField2->GetName(), s);
		ASSERT_TRUE(metaField2 == metaClass->FindField(s));
	}

	TEST(MetaTest, TestMetaTypeDeserialize)
	{
		rapidjson::Document document;
		document.Parse("2.5");
		ASSERT_FALSE(document.HasParseError());

		float value = 0.0f;
		Meta::GetMetaType<float>()->Deserialize(&value, document);
		EXPECT_FLOAT_EQ(value, 2.5f);
	}

	TEST(MetaTest, TestMetaClassDeserialize)
	{
		rapidjson::Document document;
		document.Parse(R"({ "Position": 7.0, "Automatic": false })");
		ASSERT_FALSE(document.HasParseError());

		struct PublicCar : public Car
		{
			using Car::mPosition;
			using Car::mAutomatic;
		};

		PublicCar car;
		Car::StaticGetMetaClass()->Deserialize(static_cast<Car*>(&car), document);
		EXPECT_FLOAT_EQ(car.mPosition, 7.0f);
		EXPECT_FALSE(car.mAutomatic);
	}

	TEST(MetaTest, TestMetaClassCreate)
	{
		const Meta::MetaClass metaClass("Counter", sizeof(int), nullptr, {}, [] { return new int{ 42 }; });

		const std::unique_ptr<int> instance(static_cast<int*>(metaClass.Create()));
		ASSERT_NE(instance, nullptr);
		EXPECT_EQ(*instance, 42);
	}

}
