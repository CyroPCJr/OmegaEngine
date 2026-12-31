#pragma once

#include <OmegaEngine/Inc/Omega.h>

class Shapes : public Omega::AppState
{
public:
	void Initialize() override;
	void Terminate() override;

	void Update(float deltaTime) override;
	void Render() override;

protected:
	std::vector<Omega::Graphics::VertexPC> mVertices;

private:
	Omega::Graphics::MeshBuffer mMeshBuffer;
	Omega::Graphics::VertexShader mVertexShader;
	Omega::Graphics::PixelShader mPixelShader;
};
