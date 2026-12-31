add_library(OmegaPhysics STATIC
	Src/Collision.cpp
	Src/Constraints.cpp
	Src/ParticleManager.cpp
	Src/PhysicsWorld.cpp
	Src/RigidBody.cpp
	Src/RigidBodySolver.cpp
)
add_library(Omega::Physics ALIAS OmegaPhysics)

target_include_directories(OmegaPhysics PRIVATE Inc)
target_precompile_headers(OmegaPhysics PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaPhysics PUBLIC Omega::GraphicsData)
