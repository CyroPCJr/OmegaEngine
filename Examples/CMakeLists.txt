# The examples of the engine. They run on macOS, Linux and Windows.

# Adds an example, and a test that runs it for some frames to see if it opens, draws and closes without errors.
function(omega_add_example name)
	add_executable(${name} ${ARGN})
	target_link_libraries(${name} PRIVATE Omega::Engine)

	add_test(NAME Examples.${name} COMMAND ${name})
	set_tests_properties(Examples.${name} PROPERTIES
		TIMEOUT 180 # In Debug, the examples with large images take a while to open
		ENVIRONMENT "OMEGA_EXIT_AFTER_FRAMES=10;$<$<PLATFORM_ID:Linux>:SDL_VIDEO_DRIVER=offscreen>"
	)
endfunction()

add_subdirectory(CpuBenchmark)
add_subdirectory(GpuProof)
add_subdirectory(HelloAudio)
add_subdirectory(HelloAudio3D)
add_subdirectory(RenderBenchmark)
add_subdirectory(TestGame)
add_subdirectory(VGP242/01_HelloWindow)
add_subdirectory(VGP242/02_HelloDirectX)
add_subdirectory(VGP242/03_HelloTriangle)
add_subdirectory(VGP242/04_HelloShapes)
add_subdirectory(VGP242/05_HelloCube)
add_subdirectory(VGP242/06_HelloTexturing)
add_subdirectory(VGP242/07_HelloEarth)
add_subdirectory(VGP242/08_HelloImGui)
add_subdirectory(VGP330/09_HelloLighting)
add_subdirectory(VGP330/10_HelloEarth)
add_subdirectory(VGP330/11_HelloPostProcessing)
add_subdirectory(VGP330/12_HelloShadowMapping)
add_subdirectory(VGP330/13_HelloTerrain)
add_subdirectory(VGP330/14_FinalProject)
add_subdirectory(VGP332/HelloFSM)
add_subdirectory(VGP332/HelloPathfinding)
add_subdirectory(VGP332/HelloPerception)
add_subdirectory(VGP332/HelloSteering)
add_subdirectory(VGP334/01_HelloAnimation)
add_subdirectory(VGP334/02_HelloModel)
add_subdirectory(VGP334/03_HelloModelVFX)
add_subdirectory(VGP334/04_HelloPhysics)
add_subdirectory(VGP334/05_HelloFABRIK)
add_subdirectory(VGP334/06_Hello_Physics_2)
