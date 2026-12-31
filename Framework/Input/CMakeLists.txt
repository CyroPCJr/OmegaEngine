add_library(OmegaInput STATIC
	Src/InputActionMap.cpp
	Src/InputSystem.cpp
)
add_library(Omega::Input ALIAS OmegaInput)

target_include_directories(OmegaInput PRIVATE Inc)
target_precompile_headers(OmegaInput PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaInput
	PUBLIC Omega::Core
	PRIVATE SDL3::SDL3
)
