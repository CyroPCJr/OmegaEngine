#pragma once

#include "TextureManager.h"
#include "TextureTypes.h"

namespace Omega::Graphics
{
	class SpriteBatch;
	class Texture;

	class SpriteRenderer
	{
	public:

		struct SpriteCommand
		{
			SpriteCommand(TextureId t_textureId, const Math::Vector2& t_posiiton, float t_rotation) noexcept
				: sourceRect({ 0.0f, 0.0f, 0.0f, 0.0f }), position(t_posiiton), textureId(t_textureId), rotation(t_rotation)
			{}

			SpriteCommand(TextureId t_textureId, const Math::Vector2& t_posiiton, float t_rotation, Pivot t_pivot, Flip t_flip) noexcept
				: SpriteCommand(t_textureId, t_posiiton, t_rotation)
			{
				pivot = t_pivot;
				flip = t_flip;
			}

			SpriteCommand(TextureId t_textureId, const Math::Vector2& t_posiiton, float t_rotation, const Math::Rect& t_sourceRect) noexcept
				: SpriteCommand(t_textureId, t_posiiton, t_rotation)
			{
				sourceRect = t_sourceRect;
			}

			Math::Rect sourceRect{};
			Math::Vector2 position = Math::Vector2::Zero;
			TextureId textureId{ 0u };
			Pivot pivot = Pivot::Center;
			Flip flip = Flip::None;
			float rotation{ 0.0f };
		};

		explicit SpriteRenderer();
		~SpriteRenderer() noexcept;

		SpriteRenderer(const SpriteRenderer&) = delete;
		SpriteRenderer& operator=(const SpriteRenderer&) = delete;

		SpriteRenderer(SpriteRenderer&&) = delete;
		SpriteRenderer& operator=(SpriteRenderer&&) = delete;

		// Shows the sprites of this frame
		void Render();

		void DrawSprite(SpriteCommand&& spriteCommandsArgs);

		TextureId LoadTexture(const std::filesystem::path& fileName);
		void ClearAllTextures() noexcept;

	private:
		void Draw(const Texture& texture, const SpriteCommand& command);

		std::vector<SpriteCommand> mSpriteCommands;
		std::unique_ptr<TextureManager> mTextureManager;
		std::unique_ptr<SpriteBatch> mSpriteBatch;
	};

}