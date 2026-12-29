#pragma once

#include "GraphicsSystem.h"
#include "VertexShader.h"
#include "PixelShader.h"
#include "ConstantBuffer.h"
#include "RasterizerState.h"

// Camera
#include "Camera.h"

// RenderState
#include "BlendState.h"

// Material
#include "Colors.h"
#include "Material.h"
#include "LightTypes.h"
#include "Texture.h"
#include "Sampler.h"

// Mesh
#include "Mesh.h"
#include "MeshBuffer.h"
#include "MeshBuilder.h"
#include "VertexTypes.h"

// Utility
#include "DebugUI.h"

// Renderer
#include "SimpleDraw.h"

// Animation
#include "Keyframe.h"
#include "Animation.h"
#include "AnimationBuilder.h"
#include "AnimationClip.h"
#include "AnimationSet.h"
#include "AnimationIO.h"
#include "Easing.h"
#include "Skeleton.h"
#include "SkeletonIO.h"
#include "AnimationUtil.h"

// Model
#include "MeshIO.h"
#include "ModelData.h"
#include "ModelLoader.h"

// TextureManager
#include "TextureTypes.h"
#include "TextureManager.h"

// These still depend on Direct3D 11. The macro is defined when all of them are ported.
#if defined(OMEGA_HAS_RENDERER)
#include "RenderTarget.h"
#include "ObjLoader.h"
#include "Animator.h"
#include "Model.h"
#include "SpriteRenderer.h"
#include "RendererManager.h"
#include "Font.h"
#include "FontRenderer.h"
#endif
