add_library(OmegaEngine STATIC
	Src/AnimatorComponent.cpp
	Src/App.cpp
	Src/AppGraphics.cpp
	Src/AudioService.cpp
	Src/AudioSourceComponent.cpp
	Src/CameraService.cpp
	Src/Cloth.cpp
	Src/ColliderComponent.cpp
	Src/Component.cpp
	Src/GameObject.cpp
	Src/GameObjectFactory.cpp
	Src/GameWorld.cpp
	Src/MetaRegistration.cpp
	Src/ModelComponent.cpp
	Src/Omega.cpp
	Src/PhysicsService.cpp
	Src/PointLightComponent.cpp
	Src/RenderService.cpp
	Src/RigidBodyComponent.cpp
	Src/Service.cpp
	Src/Skydome.cpp
	Src/SpotLightComponent.cpp
	Src/Terrain.cpp
	Src/TransformComponent.cpp
)
add_library(Omega::Engine ALIAS OmegaEngine)

target_include_directories(OmegaEngine
	PUBLIC "${PROJECT_SOURCE_DIR}/Engine"
	PRIVATE Inc
)
target_precompile_headers(OmegaEngine PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaEngine
	PUBLIC Omega::AI Omega::Audio Omega::Graphics Omega::Input Omega::Physics imgui::imgui
	PRIVATE SDL3::SDL3
)
