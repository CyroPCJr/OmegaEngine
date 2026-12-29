#pragma once
// =========================================================================================
// Creator: Cyro Paulino da Costa Jr.
// Omega Engine
// =========================================================================================

#include "Common.h"

// App headers
#include "App.h"
#include "AppState.h"

// Defined when the renderer is ported. Everything below still depends on Direct3D 11.
#if defined(OMEGA_HAS_RENDERER)

// Component heardes
#include "ColliderComponent.h"
#include "TransformComponent.h"

// Service headers
#include "CameraService.h"

// Terrain headers
#include "Terrain.h"

// Cloth headers
#include "Cloth.h"

// Skydome
#include "Skydome.h"

// World headers
#include "Component.h"
#include "GameObject.h"
#include "GameObjectFactory.h"
#include "GameWorld.h"
#include "Service.h"

#endif

namespace Omega 
{
	App& MainApp();
}
