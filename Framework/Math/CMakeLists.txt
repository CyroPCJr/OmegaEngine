add_library(OmegaMath STATIC
	Src/EngineMath.cpp
	Src/MetaRegistration.cpp
	Src/PerlinNoise.cpp
	Src/Random.cpp
	Src/RandomHelper.cpp
)
add_library(Omega::Math ALIAS OmegaMath)

target_include_directories(OmegaMath PRIVATE Inc)
target_precompile_headers(OmegaMath PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaMath PUBLIC Omega::Core)
