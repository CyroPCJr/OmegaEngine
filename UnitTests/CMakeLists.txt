include(GoogleTest)

add_executable(CoreTest
	CoreTest/BlockAllocatorTest.cpp
	CoreTest/HandleTest.cpp
	CoreTest/MetaTest.cpp
	CoreTest/TypedAllocatorTest.cpp
)
target_link_libraries(CoreTest PRIVATE Omega::Core GTest::gtest_main)

add_executable(MathTest
	MathTest/EngineMathTest.cpp
	MathTest/Matrix4Test.cpp
	MathTest/QuaternionTest.cpp
	MathTest/Vector3Test.cpp
)
target_link_libraries(MathTest PRIVATE Omega::Math GTest::gtest_main)

gtest_discover_tests(CoreTest)
gtest_discover_tests(MathTest)
