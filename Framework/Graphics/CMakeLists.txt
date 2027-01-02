# The part of Graphics that does not touch the GPU: meshes, animations, model files
# and the vertices collected by SimpleDraw.
add_library(OmegaGraphicsData STATIC
	Src/Animation.cpp
	Src/AnimationBuilder.cpp
	Src/AnimationClip.cpp
	Src/AnimationIO.cpp
	Src/AnimationUtil.cpp
	Src/MeshBuilder.cpp
	Src/MeshIO.cpp
	Src/MeshLods.cpp
	Src/ModelBounds.cpp
	Src/ModelLoader.cpp
	Src/ObjLoader.cpp
	Src/Pose.cpp
	Src/SimpleDraw.cpp
	Src/Skeleton.cpp
	Src/SkeletonIO.cpp
)
add_library(Omega::GraphicsData ALIAS OmegaGraphicsData)

target_include_directories(OmegaGraphicsData PRIVATE Inc)
target_precompile_headers(OmegaGraphicsData PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaGraphicsData
	PUBLIC Omega::Math
	PRIVATE meshoptimizer::meshoptimizer
)

# The Dear ImGui package has these two backends only as source files.
set(IMGUI_BACKENDS_DIR "" CACHE PATH "Folder with the backends of Dear ImGui")
add_library(OmegaImGui STATIC
	"${IMGUI_BACKENDS_DIR}/imgui_impl_sdl3.cpp"
	"${IMGUI_BACKENDS_DIR}/imgui_impl_sdlgpu3.cpp"
)
target_include_directories(OmegaImGui SYSTEM PUBLIC "${IMGUI_BACKENDS_DIR}")
target_link_libraries(OmegaImGui PUBLIC imgui::imgui SDL3::SDL3)

# The part of Graphics that draws with SDL GPU
add_library(OmegaGraphics STATIC
	Src/Animator.cpp
	Src/BlendState.cpp
	Src/Camera.cpp
	Src/ConstantBuffer.cpp
	Src/DebugUI.cpp
	Src/Font.cpp
	Src/FontRenderer.cpp
	Src/GpuContext.cpp
	Src/GraphicsSystem.cpp
	Src/MeshBuffer.cpp
	Src/Model.cpp
	Src/PixelShader.cpp
	Src/RasterizerState.cpp
	Src/RendererManager.cpp
	Src/RenderTarget.cpp
	Src/Sampler.cpp
	Src/ShaderProgram.cpp
	Src/ShadowCamera.cpp
	Src/SimpleDrawRenderer.cpp
	Src/SpriteBatch.cpp
	Src/SpriteRenderer.cpp
	Src/Texture.cpp
	Src/TextureManager.cpp
	Src/VertexShader.cpp
)
add_library(Omega::Graphics ALIAS OmegaGraphics)

target_include_directories(OmegaGraphics PRIVATE Inc)
target_precompile_headers(OmegaGraphics PRIVATE Src/Precompiled.h)
target_link_libraries(OmegaGraphics
	PUBLIC Omega::GraphicsData SDL3::SDL3
	PRIVATE OmegaImGui stb::stb
)

set(SHADERS_DIR "${PROJECT_SOURCE_DIR}/Assets/Shaders")
omega_add_shaders(OmegaShaders
	"${SHADERS_DIR}/DepthMap.fx"
	"${SHADERS_DIR}/DoGouraudShading.fx"
	"${SHADERS_DIR}/DoNothing.fx"
	"${SHADERS_DIR}/DoPhongShading.fx"
	"${SHADERS_DIR}/DoTexturing.fx"
	"${SHADERS_DIR}/DoTransform.fx"
	"${SHADERS_DIR}/Earth.fx"
	"${SHADERS_DIR}/Ocean.fx"
	"${SHADERS_DIR}/PostProcessing.fx"
	"${SHADERS_DIR}/SimpleDoNothing.fx"
	"${SHADERS_DIR}/SimpleDraw.fx"
	"${SHADERS_DIR}/Sprite.fx"
	"${SHADERS_DIR}/Standard.fx"
	"${SHADERS_DIR}/Terrain.fx"
)
add_dependencies(OmegaGraphics OmegaShaders)
