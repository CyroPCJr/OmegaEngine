# A library, so that the unit tests can draw the same scene without a window
add_library(GpuProofScene STATIC GpuScene.cpp)
target_include_directories(GpuProofScene PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(GpuProofScene PUBLIC Omega::GraphicsData SDL3::SDL3)
add_dependencies(GpuProofScene OmegaShaders)

add_executable(GpuProof Main.cpp)
target_link_libraries(GpuProof PRIVATE GpuProofScene Omega::Graphics Omega::Input)
