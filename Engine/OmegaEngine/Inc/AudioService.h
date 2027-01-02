#pragma once

#include "Service.h"

namespace Omega
{
	class AudioSourceComponent;
	class CameraService;

	// Hears the objects that have an AudioSourceComponent from the active camera of the CameraService
	class AudioService final : public Service
	{
	public:
		META_DERIVED_DECLARE

		void Terminate() override;

		void Update(float deltaTime) override;

	private:
		friend class AudioSourceComponent;
		void Register(AudioSourceComponent& component);
		void Unregister(const AudioSourceComponent& component);

		void UpdateListener(float deltaTime);

		// Zero when something moved so fast that it can only be a jump to another place
		static Math::Vector3 GetVelocity(const Math::Vector3& lastPosition, const Math::Vector3& position, float deltaTime);

		std::vector<AudioSourceComponent*> mComponents;
		std::optional<Math::Vector3> mLastPosition; // of the camera. Empty before the first update.
	};
}
