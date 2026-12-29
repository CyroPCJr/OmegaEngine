#include "Precompiled.h"
#include "SpriteRenderer.h"

#include "SpriteBatch.h"

using namespace Omega::Graphics;
using namespace Omega::Math;
using namespace std::literals;

namespace
{
	constexpr std::string_view PATH_ROOT = "../../Assets/Images"sv;

	// The point of the image that stays at the position, from 0 to 1
	Vector2 GetPivot(Pivot pivot)
	{
		static constexpr std::array<Vector2, 9> offsets =
		{
			Vector2{ 0.0f, 0.0f }, // TopLeft
			Vector2{ 0.5f, 0.0f }, // Top
			Vector2{ 1.0f, 0.0f }, // TopRight
			Vector2{ 0.0f, 0.5f }, // Left
			Vector2{ 0.5f, 0.5f }, // Center
			Vector2{ 1.0f, 0.5f }, // Right
			Vector2{ 0.0f, 1.0f }, // BottomLeft
			Vector2{ 0.5f, 1.0f }, // Bottom
			Vector2{ 1.0f, 1.0f }  // BottomRight
		};
		return offsets.at(static_cast<size_t>(pivot));
	}
}

SpriteRenderer::SpriteRenderer()
	: mTextureManager(std::make_unique<TextureManager>(PATH_ROOT)), mSpriteBatch(std::make_unique<SpriteBatch>())
{
	mSpriteBatch->Initialize();
}

SpriteRenderer::~SpriteRenderer() noexcept
{
	mSpriteBatch->Terminate();
}

void SpriteRenderer::Render()
{
	for (const auto& command : mSpriteCommands)
	{
		if (const Texture* texture = mTextureManager->GetTexture(command.textureId); texture != nullptr && texture->IsValid())
		{
			Draw(*texture, command);
		}
	}
	mSpriteCommands.clear();
	mSpriteBatch->Render();
}

void SpriteRenderer::DrawSprite(SpriteCommand&& spriteCommandsArgs)
{
	mSpriteCommands.push_back(std::move(spriteCommandsArgs));
}

TextureId SpriteRenderer::LoadTexture(const std::filesystem::path& fileName)
{
	return mTextureManager->Load(fileName);
}

void SpriteRenderer::ClearAllTextures() noexcept
{
	mTextureManager->Clear();
}

void SpriteRenderer::Draw(const Texture& texture, const SpriteCommand& command)
{
	const float textureWidth = static_cast<float>(texture.GetWidth());
	const float textureHeight = static_cast<float>(texture.GetHeight());
	// An empty rectangle means the whole image
	const Rect source = IsEmpty(command.sourceRect) ? Rect{ 0.0f, 0.0f, textureWidth, textureHeight } : command.sourceRect;
	const Vector2 size{ source.right - source.left, source.bottom - source.top };
	const Vector2 pivot = GetPivot(command.pivot);

	float left = source.left / textureWidth;
	float right = source.right / textureWidth;
	float top = source.top / textureHeight;
	float bottom = source.bottom / textureHeight;
	if (command.flip == Flip::Horizontal || command.flip == Flip::Both)
	{
		std::swap(left, right);
	}
	if (command.flip == Flip::Vertical || command.flip == Flip::Both)
	{
		std::swap(top, bottom);
	}

	// Clockwise, because y points down
	const float sine = std::sin(command.rotation);
	const float cosine = std::cos(command.rotation);
	const auto createCorner = [&](float x, float y, float u, float v) -> SpriteBatch::Vertex
	{
		const float offsetX = (x - pivot.x) * size.x;
		const float offsetY = (y - pivot.y) * size.y;
		return
		{
			{ command.position.x + offsetX * cosine - offsetY * sine, command.position.y + offsetX * sine + offsetY * cosine, 0.0f },
			Colors::White,
			{ u, v }
		};
	};
	mSpriteBatch->Add(texture.GetTexture(),
	{
		createCorner(0.0f, 0.0f, left, top),
		createCorner(1.0f, 0.0f, right, top),
		createCorner(1.0f, 1.0f, right, bottom),
		createCorner(0.0f, 1.0f, left, bottom)
	});
}
