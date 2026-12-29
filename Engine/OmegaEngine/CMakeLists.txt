# Only the application loop is ported. Game objects, components and services still
# depend on Direct3D 11, and are added here together with the renderer, when
# OMEGA_HAS_RENDERER is defined.
add_library(OmegaEngine STATIC
	Src/App.cpp
	Src/AppGraphicsBlank.cpp
	Src/Omega.cpp
)
add_library(Omega::Engine ALIAS OmegaEngine)

target_include_directories(OmegaEngine
	PUBLIC "${PROJECT_SOURCE_DIR}/Engine"
	PRIVATE Inc
)
target_precompile_headers(OmegaEngine PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaEngine
	PUBLIC Omega::AI Omega::Input Omega::Physics
	PRIVATE SDL3::SDL3
)
