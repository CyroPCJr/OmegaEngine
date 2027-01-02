#include "Precompiled.h"
#include "MetaRegistration.h"

#include "Component.h"
#include "GameObject.h"

// Components
#include "AnimatorComponent.h"
#include "AudioSourceComponent.h"
#include "ColliderComponent.h"
#include "ModelComponent.h"
#include "RigidBodyComponent.h"
#include "TransformComponent.h"

using namespace Omega;

void Omega::StaticMetaRegister()
{
	// Add MetaClass registration here...
	// e.g META_REGISTER(Foo);

	META_REGISTER(Component);
	META_REGISTER(GameObject);

	META_REGISTER(AnimatorComponent);
	META_REGISTER(AudioSourceComponent);
	META_REGISTER(ColliderComponent);
	META_REGISTER(ModelComponent);
	META_REGISTER(RigidBodyComponent);
	META_REGISTER(TransformComponent);
}