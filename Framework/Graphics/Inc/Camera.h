#pragma once

namespace Omega::Graphics
{

	// This camera assumes Yaxis as up direction You cannot
	// look straight up nor straight down
	class Camera final
	{
	public:
		void SetPosition(const Math::Vector3& position) noexcept;
		void SetDirection(const Math::Vector3& direction);
		void SetLookAt(const Math::Vector3& target);

		// 2 degrees of freedom for translation
		void Walk(float distance);
		void Strafe(float distance);
		void Rise(float distance);

		// 2 degrees of freedom for rotations
		void Yaw(float radian); // left and right
		void Pitch(float radian); // top and down

		void SetFov(float fov);
		void SetAspectRatio(float ratio) noexcept;
		void SetNearPlane(float nearPlane) noexcept;
		void SetFarPlane(float farPlane) noexcept;

		const Math::Vector3& GetPosition() const noexcept { return mPosition; }
		const Math::Vector3& GetDirection() const noexcept { return mDirection; }
		float GetNearPlane() const noexcept { return mNearPlane; }
		float GetFarPlane() const noexcept { return mFarPlane; }

		Math::Matrix4 GetViewMatrix() const;
		Math::Matrix4 GetOrthoGraphiMatrix(float width, float height) const noexcept;

		Math::Matrix4 GetPerspectiveMatrix() const;

		// What the camera sees with the perspective matrix
		Math::Frustum GetFrustum() const;

	private:
		Math::Vector3 mPosition = Math::Vector3::Zero;
		Math::Vector3 mDirection = Math::Vector3::ZAxis;

		float mFov{ 60.0f * Math::Constants::DegToRad };
		float mAspectRatio{ 0.0f };
		float mNearPlane{ 1.0f };
		float mFarPlane{ 10000.0f };
	};
}