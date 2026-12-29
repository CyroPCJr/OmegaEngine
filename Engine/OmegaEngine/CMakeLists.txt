# Game objects, components and services are added here when all of Graphics is ported,
# and OMEGA_HAS_RENDERER is defined.
add_library(OmegaEngine STATIC
	Src/App.cpp
	Src/AppGraphics.cpp
	Src/Omega.cpp
)
add_library(Omega::Engine ALIAS OmegaEngine)

target_include_directories(OmegaEngine
	PUBLIC "${PROJECT_SOURCE_DIR}/Engine"
	PRIVATE Inc
)
target_precompile_headers(OmegaEngine PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaEngine
	PUBLIC Omega::AI Omega::Graphics Omega::Input Omega::Physics
	PRIVATE SDL3::SDL3
)
