#pragma once

#include "BlendState.h"
#include "ConstantBuffer.h"
#include "FrameVertices.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "VertexTypes.h"

struct SDL_GPUTexture;

namespace Omega::Graphics
{
	// Collects rectangles in the pixels of the screen, and draws them together.
	// The later ones cover the others, and all of them cover the 3D scene.
	class SpriteBatch final
	{
	public:
		struct Vertex
		{
			VERTEX_FORMAT(VE_Position | VE_Color | VE_TextCoord);
			Math::Vector3 position;
			Color color;
			Math::Vector2 texCoord;
		};

		void Initialize();
		void Terminate();

		// In the order top left, top right, bottom right, bottom left
		void Add(SDL_GPUTexture* texture, const std::array<Vertex, 4>& corners);
		void Render();

	private:
		struct Group
		{
			SDL_GPUTexture* texture = nullptr;
			uint32_t firstVertex = 0;
			uint32_t vertexCount = 0;
		};

		std::vector<Vertex> mVertices;
		std::vector<Group> mGroups;
		FrameVertices<Vertex> mFrameVertices;
		VertexShader mVertexShader;
		PixelShader mPixelShader;
		TypedConstantBuffer<Math::Matrix4> mTransformBuffer;
		BlendState mBlendState;
	};
}
