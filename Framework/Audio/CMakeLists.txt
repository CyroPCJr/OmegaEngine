add_library(OmegaAudio STATIC
	Src/AudioSystem.cpp
	Src/Miniaudio.cpp
)
add_library(Omega::Audio ALIAS OmegaAudio)

target_include_directories(OmegaAudio PRIVATE Inc)
target_precompile_headers(OmegaAudio PRIVATE Src/Precompiled.h)
# The code of miniaudio does not expect other headers before its own
set_source_files_properties(Src/Miniaudio.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
target_link_libraries(OmegaAudio
	PUBLIC Omega::Core Omega::Math
	PRIVATE miniaudio::miniaudio stb::stb
)
