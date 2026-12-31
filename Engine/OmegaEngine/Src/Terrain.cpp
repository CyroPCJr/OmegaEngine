#include "Precompiled.h"
#include "Terrain.h"

#include <imgui.h>

using namespace Omega;

void Terrain::Initialize(uint32_t numRows, uint32_t numCols, float cellSize)
{
	mNumRows = numRows;
	mNumCols = numCols;
	mNumCellsInCol = mNumRows - 1;
	mNumCellsInRow = mNumCols - 1;
	mNumCell = mNumCellsInCol * mNumCellsInRow;
	mCellSize = cellSize;

	mConstantBuffer.Initialize();
	mTerrainVertexShader.Initialize(L"../../Assets/Shaders/Terrain.fx", Graphics::Vertex::Format);
	mTerrainPixelShader.Initialize(L"../../Assets/Shaders/Terrain.fx");

	mSampler.Initialize(Graphics::Sampler::Filter::Anisotropic, Graphics::Sampler::AddressMode::Wrap);
	mGrassTexture.emplace("../../Assets/Images/grass_2048.jpg");

	GenerateIndices();
	GenerateVertices();

	mMeshBuffer.Initialize(mMesh, true);
}

void Terrain::Terminate()
{
	mMeshBuffer.Terminate();
	mGrassTexture.reset();
	mSampler.Terminate();
	mTerrainPixelShader.Terminate();
	mTerrainVertexShader.Terminate();
	mConstantBuffer.Terminate();
}

void Terrain::LoadHeightmap(const std::filesystem::path& filePath)
{
	FILE* file = Core::FileOpen(filePath, "rb");
	if (file == nullptr)
	{
		LOG("[Terrain] -- Failed to open the heightmap %s.", filePath.string().c_str());
		return;
	}

	fseek(file, 0L, SEEK_END);
	uint32_t fileSize = ftell(file);
	uint32_t dimension = static_cast<uint32_t>(sqrtf(static_cast<float>(fileSize)));
	fseek(file, 0L, SEEK_SET);

	for (uint32_t z = 0; z < mNumRows && z < dimension; ++z)
	{
		for (uint32_t x = 0; x < mNumCols && x < dimension; ++x)
		{
			float height = (fgetc(file) / 255.0f) * mheightScale;
			mMesh.vertices[x + ((mNumCols - z - 1) * mNumCols)].position.y = height;

		}
	}
	fclose(file);

	Graphics::MeshBuilder::ComputeNormals(mMesh);
	mMeshBuffer.Update(mMesh.vertices.data(), static_cast<uint32_t>(mMesh.vertices.size()));
}

void Terrain::SetHeightScale(float scale)
{
	mheightScale = scale;
}

void Terrain::SetDirectionalLight(const Graphics::DirectionalLight& light)
{
	mConstantData.directionalLight = light;
}

void Terrain::Render(const Graphics::Camera& camera)
{
	//auto world = Math::Matrix4::Identity;
	auto world = Math::Matrix4::Translation(mTerrainPosition);
	auto view = camera.GetViewMatrix();
	auto projection = camera.GetPerspectiveMatrix();

	mConstantData.world = Math::Transpose(world);
	mConstantData.wvp = Math::Transpose(world * view * projection);
	mConstantData.viewPosition = camera.GetPosition();
	mConstantBuffer.Update(mConstantData);
	mConstantBuffer.BindVS();
	mConstantBuffer.BindPS();

	mSampler.BindPS();
	mGrassTexture->BindPS(0);

	mTerrainVertexShader.Bind();
	mTerrainPixelShader.Bind();

	mMeshBuffer.Draw();
}

void Terrain::DrawEditorUI()
{
	constexpr float max = 500.0f;

	ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::SliderFloat("Position X", &mTerrainPosition.x, 0.0f, max);
	ImGui::SliderFloat("Position Y ", &mTerrainPosition.y, 0.0f, max);
	ImGui::SliderFloat("Position Z", &mTerrainPosition.z, 0.0f, max);
	ImGui::End();
}

void Terrain::SetPosition(const Math::Vector3& newPos)
{
	mTerrainPosition = newPos;
}

void Terrain::GenerateIndices()
{
	mMesh.indices.clear();
	mMesh.indices.reserve(mNumCell * 6);
	for (uint32_t x = 0; x < mNumCellsInRow; ++x)
	{
		for (uint32_t z = 0; z < mNumCellsInCol; ++z)
		{
			// lt --- rt
			// | \    |
			// |  \   |
			// |   \  |
			// lb --- rb

			uint32_t lb = x + (z * mNumCols);
			uint32_t lt = x + ((z + 1) * mNumCols);
			uint32_t rb = (x + 1) + (z * mNumCols);
			uint32_t rt = (x + 1) + ((z + 1) * mNumCols);

			mMesh.indices.push_back(lb);
			mMesh.indices.push_back(lt);
			mMesh.indices.push_back(rb);

			mMesh.indices.push_back(lt);
			mMesh.indices.push_back(rt);
			mMesh.indices.push_back(rb);
		}
	}
}

void Terrain::GenerateVertices()
{
	mMesh.vertices.clear();
	mMesh.vertices.reserve(mNumRows * mNumCols);

	for (uint32_t z = 0; z < mNumRows; ++z)
	{
		for (uint32_t x = 0; x < mNumCols; ++x)
		{
			auto& vertex = mMesh.vertices.emplace_back();
			vertex.position = { x * mCellSize, 0.0f, z * mCellSize };
			vertex.normal = Math::Vector3::YAxis;
			vertex.tangent = Math::Vector3::XAxis;
			vertex.texcoord = { static_cast<float>(x) / mNumCellsInCol,
							  1.0f - (static_cast<float>(z) / mNumCellsInRow) };
		}
	}
}