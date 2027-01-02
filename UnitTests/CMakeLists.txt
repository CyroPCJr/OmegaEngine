include(GoogleTest)

# The build runs each test program to list its tests. The default limit of 5 seconds is too short
# for a busy Windows runner.
set(DISCOVERY DISCOVERY_TIMEOUT 60)

add_executable(CoreTest
	TestMain.cpp
	CoreTest/BlockAllocatorTest.cpp
	CoreTest/DebugUtilTest.cpp
	CoreTest/HandleTest.cpp
	CoreTest/MetaTest.cpp
	CoreTest/TypedAllocatorTest.cpp
	CoreTest/WindowTest.cpp
)
target_link_libraries(CoreTest PRIVATE Omega::Core SDL3::SDL3 GTest::gtest)

add_executable(MathTest
	TestMain.cpp
	MathTest/EngineMathTest.cpp
	MathTest/IntersectionTest.cpp
	MathTest/FrustumTest.cpp
	MathTest/Matrix4Test.cpp
	MathTest/QuaternionTest.cpp
	MathTest/RandomTest.cpp
	MathTest/Vector3Test.cpp
)
target_link_libraries(MathTest PRIVATE Omega::Math GTest::gtest)

add_executable(PhysicsTest
	TestMain.cpp
	PhysicsTest/CollisionTest.cpp
	PhysicsTest/PhysicsWorldTest.cpp
	PhysicsTest/RigidBodyTest.cpp
)
target_link_libraries(PhysicsTest PRIVATE Omega::Physics GTest::gtest)

add_executable(AITest
	TestMain.cpp
	AITest/AgentTest.cpp
	AITest/DecisionTest.cpp
	AITest/PathfindingTest.cpp
	AITest/PerceptionTest.cpp
)
target_link_libraries(AITest PRIVATE Omega::AI GTest::gtest)

add_executable(AudioTest
	TestMain.cpp
	AudioTest/AudioSystemTest.cpp
)
target_link_libraries(AudioTest PRIVATE Omega::Audio GTest::gtest)
target_compile_definitions(AudioTest PRIVATE OMEGA_ASSETS_DIR="${PROJECT_SOURCE_DIR}/Assets")

add_executable(InputTest
	TestMain.cpp
	InputTest/InputActionMapTest.cpp
	InputTest/InputSystemTest.cpp
)
target_link_libraries(InputTest PRIVATE Omega::Input SDL3::SDL3 GTest::gtest)

add_executable(EngineTest
	TestMain.cpp
	EngineTest/AppTest.cpp
	EngineTest/AudioSourceComponentTest.cpp
	EngineTest/GameWorldTest.cpp
	EngineTest/RigidBodyComponentTest.cpp
	EngineTest/SceneTest.cpp
)
target_link_libraries(EngineTest PRIVATE Omega::Engine SDL3::SDL3 GTest::gtest)
target_compile_definitions(EngineTest PRIVATE OMEGA_ASSETS_DIR="${PROJECT_SOURCE_DIR}/Assets")

# Converts a real .fbx with ModelImporter and then checks the files it wrote.
set(CONVERTED_MODEL_DIR "${CMAKE_CURRENT_BINARY_DIR}/ConvertedModel")
file(MAKE_DIRECTORY "${CONVERTED_MODEL_DIR}")
add_test(NAME ModelImporter.ConvertFbx
	COMMAND ModelImporter
		"${PROJECT_SOURCE_DIR}/Assets/Models/Capoeira/Capoeira.fbx"
		"${CONVERTED_MODEL_DIR}/Capoeira.model"
)
set_tests_properties(ModelImporter.ConvertFbx PROPERTIES FIXTURES_SETUP ConvertedModel TIMEOUT 60)

add_executable(GraphicsTest
	TestMain.cpp
	GraphicsTest/AnimationIOTest.cpp
	GraphicsTest/AnimatorTest.cpp
	GraphicsTest/DebugUITest.cpp
	GraphicsTest/GraphicsSystemTest.cpp
	GraphicsTest/EasingTest.cpp
	GraphicsTest/MeshBuilderTest.cpp
	GraphicsTest/MeshIOTest.cpp
	GraphicsTest/MeshLodsTest.cpp
	GraphicsTest/ModelBoundsTest.cpp
	GraphicsTest/ModelImporterTest.cpp
	GraphicsTest/ModelLoaderTest.cpp
	GraphicsTest/ObjLoaderTest.cpp
	GraphicsTest/ShadowCameraTest.cpp
	GraphicsTest/SimpleDrawTest.cpp
)
target_link_libraries(GraphicsTest PRIVATE Omega::Graphics GTest::gtest)
target_compile_definitions(GraphicsTest PRIVATE
	OMEGA_CONVERTED_MODEL="${CONVERTED_MODEL_DIR}/Capoeira.model"
	OMEGA_EXPECTED_MODEL="${PROJECT_SOURCE_DIR}/Assets/Models/Capoeira/Capoeira.model"
)

# On Linux, the offscreen driver gives access to Vulkan without a screen.
set(GPU_WITHOUT_SCREEN ENVIRONMENT "$<$<PLATFORM_ID:Linux>:SDL_VIDEO_DRIVER=offscreen>")

# The dummy video driver creates windows without a screen, which CI does not have.
set(NO_SCREEN ENVIRONMENT "SDL_VIDEO_DRIVER=dummy")
gtest_discover_tests(CoreTest ${DISCOVERY} PROPERTIES TIMEOUT 60 ${NO_SCREEN})
gtest_discover_tests(MathTest ${DISCOVERY} PROPERTIES TIMEOUT 60)
gtest_discover_tests(PhysicsTest ${DISCOVERY} PROPERTIES TIMEOUT 60)
gtest_discover_tests(AITest ${DISCOVERY} PROPERTIES TIMEOUT 60)
gtest_discover_tests(AudioTest ${DISCOVERY} PROPERTIES TIMEOUT 60)
gtest_discover_tests(InputTest ${DISCOVERY} PROPERTIES TIMEOUT 60 ${NO_SCREEN})
gtest_discover_tests(EngineTest ${DISCOVERY} PROPERTIES TIMEOUT 60 ${GPU_WITHOUT_SCREEN})
gtest_discover_tests(GraphicsTest ${DISCOVERY} PROPERTIES TIMEOUT 60 FIXTURES_REQUIRED ConvertedModel ${GPU_WITHOUT_SCREEN})
