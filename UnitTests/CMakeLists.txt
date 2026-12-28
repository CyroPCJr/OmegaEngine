include(GoogleTest)

add_executable(CoreTest
	TestMain.cpp
	CoreTest/BlockAllocatorTest.cpp
	CoreTest/HandleTest.cpp
	CoreTest/MetaTest.cpp
	CoreTest/TypedAllocatorTest.cpp
)
target_link_libraries(CoreTest PRIVATE Omega::Core GTest::gtest)

add_executable(MathTest
	TestMain.cpp
	MathTest/EngineMathTest.cpp
	MathTest/Matrix4Test.cpp
	MathTest/QuaternionTest.cpp
	MathTest/Vector3Test.cpp
)
target_link_libraries(MathTest PRIVATE Omega::Math GTest::gtest)

gtest_discover_tests(CoreTest PROPERTIES TIMEOUT 60)
gtest_discover_tests(MathTest PROPERTIES TIMEOUT 60)
