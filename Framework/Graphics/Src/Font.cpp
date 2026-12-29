#include "Precompiled.h"
#include "Font.h"

#include "GpuContext.h"
#include "SpriteBatch.h"

#include <SDL3/SDL.h>

#include <cmath>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__GNUC__)
// The static functions that nobody calls
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include <stb_truetype.h>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	constexpr int FIRST_CHARACTER = 32;
	constexpr int CHARACTER_COUNT = 224; // until the end of Latin-1
	constexpr int MIN_SIZE = 4;
	constexpr int MAX_SIZE = 256;

	const char* GetFileName(FontType font)
	{
		return font == FontType::Arial ? "../../Assets/Fonts/LiberationSans-Regular.ttf" : "../../Assets/Fonts/LiberationMono-Regular.ttf";
	}
}

struct Font::Atlas
{
	std::array<stbtt_packedchar, CHARACTER_COUNT> characters{};
	SDL_GPUTexture* texture = nullptr;
	int textureSize = 0;
	float ascent = 0.0f;
	float lineHeight = 0.0f;
};

Font::Font(const FontType& font)
	: mSpriteBatch(std::make_unique<SpriteBatch>())
{
	mSpriteBatch->Initialize();

	size_t size = 0;
	if (void* file = SDL_LoadFile(GetFileName(font), &size))
	{
		const auto* bytes = static_cast<const unsigned char*>(file);
		mFile.assign(bytes, bytes + size);
		SDL_free(file);
	}
	else
	{
		LogGpuError("Failed to load a font");
	}
}

Font::~Font()
{
	mSpriteBatch->Terminate();
	if (GpuContext* context = GetGpuContext())
	{
		for (const auto& [size, atlas] : mAtlases)
		{
			context->Release(atlas->texture);
		}
	}
}

const Font::Atlas* Font::GetAtlas(float size)
{
	GpuContext* context = GetGpuContext();
	if (mFile.empty() || context == nullptr)
	{
		return nullptr;
	}

	const int pixelSize = std::clamp(static_cast<int>(std::lround(size)), MIN_SIZE, MAX_SIZE);
	const auto [iter, isNew] = mAtlases.try_emplace(pixelSize);
	if (!isNew)
	{
		return iter->second.get();
	}
	iter->second = std::make_unique<Atlas>();
	Atlas& atlas = *iter->second;

	// The size of a font is the one of its em square, and stb wants that as a negative number
	const float fontSize = STBTT_POINT_SIZE(static_cast<float>(pixelSize));
	float descent = 0.0f;
	float lineGap = 0.0f;
	stbtt_GetScaledFontVMetrics(mFile.data(), 0, fontSize, &atlas.ascent, &descent, &lineGap);
	atlas.lineHeight = atlas.ascent - descent + lineGap;

	// Try a larger texture until everything fits
	std::vector<unsigned char> alpha;
	bool fits = false;
	for (atlas.textureSize = 128; !fits && atlas.textureSize < 8192;)
	{
		atlas.textureSize *= 2;
		alpha.assign(static_cast<size_t>(atlas.textureSize) * atlas.textureSize, 0);
		stbtt_pack_context pack{};
		stbtt_PackBegin(&pack, alpha.data(), atlas.textureSize, atlas.textureSize, 0, 1, nullptr);
		fits = stbtt_PackFontRange(&pack, mFile.data(), 0, fontSize, FIRST_CHARACTER, CHARACTER_COUNT, atlas.characters.data()) != 0;
		stbtt_PackEnd(&pack);
	}

	// White, with the shape of the characters in the alpha
	std::vector<uint32_t> pixels(alpha.size());
	std::transform(alpha.begin(), alpha.end(), pixels.begin(), [](unsigned char value) { return 0x00FFFFFFu | (static_cast<uint32_t>(value) << 24); });
	const uint32_t textureSize = static_cast<uint32_t>(atlas.textureSize);
	atlas.texture = context->CreateTexture(pixels.data(), textureSize, textureSize, false);
	return &atlas;
}

void Font::Draw(const wchar_t* str, float x, float y, float size, const Color& color)
{
	Draw(std::wstring_view(str), { x, y }, size, color);
}

void Font::Draw(const wchar_t* str, const Vector2& position, float size, const Color& color)
{
	Draw(std::wstring_view(str), position, size, color);
}

void Font::Draw(std::wstring_view str, const Vector2& position, float size, const Color& color)
{
	const Atlas* atlas = GetAtlas(size);
	if (atlas == nullptr)
	{
		return;
	}

	// The line is on whole pixels, to keep the text sharp
	const float startX = std::round(position.x);
	float x = startX;
	float baseline = std::round(position.y + atlas->ascent);
	for (const wchar_t character : str)
	{
		if (character == L'\n')
		{
			x = startX;
			baseline += std::round(atlas->lineHeight);
			continue;
		}
		if (character < FIRST_CHARACTER)
		{
			continue;
		}

		int index = static_cast<int>(character) - FIRST_CHARACTER;
		if (index >= CHARACTER_COUNT)
		{
			index = L'?' - FIRST_CHARACTER;
		}
		stbtt_aligned_quad quad{};
		stbtt_GetPackedQuad(atlas->characters.data(), atlas->textureSize, atlas->textureSize, index, &x, &baseline, &quad, 1);
		if (quad.x1 > quad.x0)
		{
			mSpriteBatch->Add(atlas->texture,
			{
				SpriteBatch::Vertex{ { quad.x0, quad.y0, 0.0f }, color, { quad.s0, quad.t0 } },
				SpriteBatch::Vertex{ { quad.x1, quad.y0, 0.0f }, color, { quad.s1, quad.t0 } },
				SpriteBatch::Vertex{ { quad.x1, quad.y1, 0.0f }, color, { quad.s1, quad.t1 } },
				SpriteBatch::Vertex{ { quad.x0, quad.y1, 0.0f }, color, { quad.s0, quad.t1 } }
			});
		}
	}
}

void Font::Render()
{
	mSpriteBatch->Render();
}
