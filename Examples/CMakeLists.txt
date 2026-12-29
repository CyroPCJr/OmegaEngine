# The examples that already run on macOS, Linux and Windows.
# The others stay in the VGP* folders of the root until they are ported.

# Adds an example, and a test that runs it for some frames to see if it opens, draws and closes without errors.
function(omega_add_example name)
	add_executable(${name} ${ARGN})
	target_link_libraries(${name} PRIVATE Omega::Engine)

	add_test(NAME Examples.${name} COMMAND ${name})
	set_tests_properties(Examples.${name} PROPERTIES
		TIMEOUT 60
		ENVIRONMENT "OMEGA_EXIT_AFTER_FRAMES=10;$<$<PLATFORM_ID:Linux>:SDL_VIDEO_DRIVER=offscreen>"
	)
endfunction()

add_subdirectory(GpuProof)
add_subdirectory(VGP242/01_HelloWindow)
add_subdirectory(VGP242/02_HelloDirectX)
add_subdirectory(VGP242/03_HelloTriangle)
add_subdirectory(VGP242/04_HelloShapes)
add_subdirectory(VGP242/05_HelloCube)
add_subdirectory(VGP242/06_HelloTexturing)
add_subdirectory(VGP242/07_HelloEarth)
add_subdirectory(VGP242/08_HelloImGui)
