#pragma once
#include "Colors.h"

struct SDL_GPUTexture;

namespace Omega::Graphics
{
	class SpriteBatch;

	// Each one uses a free font from Assets/Fonts, because the originals only exist on Windows
	enum class FontType
	{
		Arial, // Liberation Sans, with the same widths
		CourierNew, // Liberation Mono, with the same widths
		Consolas, // Liberation Mono
	};

	class Font final
	{
	public:

		explicit Font(const FontType& font = FontType::Consolas);
		~Font();

		//copy constructor
		Font(const Font&) = delete;
		//copy assignment
		Font& operator=(const Font&) = delete;
		//move constructor
		Font(Font&&) = delete;
		//move assigment
		Font& operator=(Font&&) = delete;

		// Position is the top left corner of the text, and size is in pixels.
		// It has the characters of Latin-1, which covers Portuguese. The others appear as a question mark.
		void Draw(const wchar_t* str, float x, float y, float size, const Color& color);
		void Draw(const wchar_t* str, const Math::Vector2& position, float size, const Color& color);
		void Draw(std::wstring_view str, const Math::Vector2& position, float size, const Color& color);

		// Shows what Draw collected
		void Render();

	private:
		struct Atlas;

		// The characters of one size, or null when the font could not be loaded
		const Atlas* GetAtlas(float size);

		std::vector<unsigned char> mFile;
		std::map<int, std::unique_ptr<Atlas>> mAtlases;
		std::unique_ptr<SpriteBatch> mSpriteBatch;
	};
}
