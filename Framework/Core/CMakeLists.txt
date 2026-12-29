add_library(OmegaCore STATIC
	Src/BlockAllocator.cpp
	Src/DebugUtil.cpp
	Src/FileUtil.cpp
	Src/FpsHelper.cpp
	Src/MetaArray.cpp
	Src/MetaClass.cpp
	Src/MetaField.cpp
	Src/MetaPointer.cpp
	Src/MetaRegistration.cpp
	Src/MetaRegistry.cpp
	Src/MetaType.cpp
	Src/TimeUtil.cpp
	Src/Window.cpp
)
add_library(Omega::Core ALIAS OmegaCore)

if(WIN32)
	target_sources(OmegaCore PRIVATE
		Src/DialogBoxUtil.cpp
		Src/WindowMessageHandler.cpp
	)
endif()

target_include_directories(OmegaCore
	PUBLIC "${PROJECT_SOURCE_DIR}/Framework"
	PRIVATE Inc
)
target_precompile_headers(OmegaCore PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaCore
	PUBLIC OmegaOptions rapidjson
	PRIVATE SDL3::SDL3
)
