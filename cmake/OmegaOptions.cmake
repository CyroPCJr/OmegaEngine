# Compiler options shared by every Omega target.
add_library(OmegaOptions INTERFACE)

if(MSVC)
	target_compile_options(OmegaOptions INTERFACE
		/W4
		/permissive-
		/utf-8
		/Zc:__cplusplus
		/Zc:preprocessor # needed by __VA_OPT__
	)
else()
	target_compile_options(OmegaOptions INTERFACE -Wall -Wextra -Wno-unknown-pragmas)
	# MSVC defines _DEBUG by itself. The engine uses it to turn on LOG and OMEGAASSERT.
	target_compile_definitions(OmegaOptions INTERFACE $<$<CONFIG:Debug>:_DEBUG>)
endif()

if(OMEGA_THREAD_SANITIZER)
	if(MSVC)
		message(FATAL_ERROR "MSVC does not have ThreadSanitizer.")
	endif()
	target_compile_options(OmegaOptions INTERFACE -fsanitize=thread)
	target_link_options(OmegaOptions INTERFACE -fsanitize=thread)
endif()

if(WIN32)
	# The engine uses the standard fopen and fscanf, because the _s versions only exist in MSVC.
	target_compile_definitions(OmegaOptions INTERFACE UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
endif()
