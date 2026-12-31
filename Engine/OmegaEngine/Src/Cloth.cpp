#include "Precompiled.h"
#include "Cloth.h"

#include <Math/Inc/RandomHelper.h>
#include <Physics/Inc/Particle.h>

using namespace Omega;
using namespace Omega::Graphics;
using namespace Omega::Math;
using namespace Omega::Physics;
using namespace Omega::Core;

void Cloth::Initialize(const Settings& settings)
{
	mSettings = settings;
	PhysicsWorld::Settings physicsSettings;
	physicsSettings.gravity = { 0.0f, -9.8f, 0.0f };
	physicsSettings.drag = 0.3f;
	physicsSettings.iterations = 1;
	mPhysicsWorld.Initilize(physicsSettings);

	mMeshPlane = MeshBuilder::CreatePlanePX(static_cast<int>(mSettings.width), static_cast<int>(mSettings.height));
	mMeshBuffer.Initialize(mMeshPlane, true);

	const std::filesystem::path doTexturingShaderPath = L"../../Assets/Shaders/DoTexturing.fx";
	mVertexShader.Initialize(doTexturingShaderPath, VertexPX::Format);
	mPixelShader.Initialize(doTexturingShaderPath);
	mSampler.Initialize(Sampler::Filter::Anisotropic, Sampler::AddressMode::Border);
	mTexture.emplace(mSettings.path);

	mConstantBuffer.Initialize(sizeof(Matrix4));
	mRasterizer.Initialize(RasterizerState::CullMode::None, RasterizerState::FillMode::Solid);

	InitializeParticles();
}

void Cloth::Render(const Camera& camera)
{
	if (!mShowCloth) return;
	if (mShowTexture)
	{
		auto view = camera.GetViewMatrix();
		auto projection = camera.GetPerspectiveMatrix();

		mConstantBuffer.BindVS();
		mVertexShader.Bind();
		mPixelShader.Bind();
		mSampler.BindPS();
		mTexture->BindPS();

		auto matrixViewProjection = Transpose(view * projection);
		mConstantBuffer.Update(&matrixViewProjection);
		mMeshBuffer.Update(mMeshPlane.vertices.data(), static_cast<uint32_t>(mMeshPlane.vertices.size()));

		mRasterizer.Set();
		mMeshBuffer.Draw();
		mRasterizer.Clear();
	}
	else
	{
		mPhysicsWorld.DebugDraw();
	}
}

void Cloth::Update(float deltaTime)
{
	mPhysicsWorld.Update(deltaTime);

	if (mShowCloth)
	{
		const auto particles = mPhysicsWorld.GetParticleManager().GetAllParticles();
		for (size_t i = 0; i < particles.size(); ++i)
		{
			mMeshPlane.vertices[i].position = particles[i]->position;
		}
	}
}

void Cloth::Terminate()
{
	mConstantBuffer.Terminate();
	mTexture.reset();
	mSampler.Terminate();
	mPixelShader.Terminate();
	mVertexShader.Terminate();
	mMeshBuffer.Terminate();
	mRasterizer.Terminate();
}

void Cloth::InitializeParticles()
{
	const Vector3 offset = { -0.5f * mSettings.width + mSettings.startPosition.x, 0.5f * mSettings.height + mSettings.startPosition.y, mSettings.startPosition.z };
	mPhysicsWorld.Clear(true);

	RandomHelper randomHelper;
	ParticleManager& particleManager = mPhysicsWorld.GetParticleManager();
	std::vector<Particle*> particles; // In the same order as the vertices of the mesh
	particles.reserve(mSettings.width * mSettings.height);
	for (size_t y = 0; y < mSettings.height; ++y)
	{
		for (size_t x = 0; x < mSettings.width; ++x)
		{
			Particle& particle = particleManager.AddParticle({ offset.x + static_cast<float>(x), offset.y - static_cast<float>(y), offset.z });
			particle.SetVelocity(randomHelper.RandomVector3({ -0.05f, -0.01f, -0.05f }, { 0.01f, 0.5f, 0.05f }));
			particle.radius = 0.1f;
			particle.bounce = 0.3f;
			particles.push_back(&particle);
		}
	}

	auto& constraints = particleManager.GetConstraints();
	for (size_t y = 0; y < mSettings.height; ++y)
	{
		for (size_t x = 0; x < mSettings.width; ++x)
		{
			const size_t index = (y * mSettings.width) + x;
			if (y == 0) // The cloth hangs from its first row
			{
				constraints.push_back(std::make_unique<Fixed>(particles[index]));
			}
			if (x + 1 < mSettings.width)
			{
				constraints.push_back(std::make_unique<Spring>(particles[index], particles[index + 1]));
			}
			if (y + 1 < mSettings.height)
			{
				constraints.push_back(std::make_unique<Spring>(particles[index], particles[index + mSettings.width]));
			}
		}
	}
}
