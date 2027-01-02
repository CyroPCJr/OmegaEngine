#pragma once
// =========================================================================================
// Creator: Cyro Paulino da Costa Jr.
// Omega Engine
// =========================================================================================

#include "Common.h"

// App headers
#include "App.h"
#include "AppState.h"

// Component heardes
#include "AnimatorComponent.h"
#include "AudioSourceComponent.h"
#include "ColliderComponent.h"
#include "ModelComponent.h"
#include "PointLightComponent.h"
#include "RigidBodyComponent.h"
#include "SpotLightComponent.h"
#include "TransformComponent.h"

// Service headers
#include "AudioService.h"
#include "CameraService.h"
#include "PhysicsService.h"
#include "RenderService.h"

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

namespace Omega 
{
	App& MainApp();
}
