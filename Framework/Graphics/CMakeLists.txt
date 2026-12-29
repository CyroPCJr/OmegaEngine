# The part of Graphics that does not touch the GPU: meshes, animations, model files
# and the vertices collected by SimpleDraw. The Direct3D 11 sources are not built yet.
add_library(OmegaGraphicsData STATIC
	Src/Animation.cpp
	Src/AnimationBuilder.cpp
	Src/AnimationClip.cpp
	Src/AnimationIO.cpp
	Src/AnimationUtil.cpp
	Src/MeshBuilder.cpp
	Src/MeshIO.cpp
	Src/ModelLoader.cpp
	Src/SimpleDraw.cpp
	Src/Skeleton.cpp
	Src/SkeletonIO.cpp
)
add_library(Omega::GraphicsData ALIAS OmegaGraphicsData)

target_include_directories(OmegaGraphicsData PRIVATE Inc)
target_precompile_headers(OmegaGraphicsData PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaGraphicsData PUBLIC Omega::Math)
