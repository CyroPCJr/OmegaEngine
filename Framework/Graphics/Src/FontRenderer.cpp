#include "Precompiled.h"
#include "FontRenderer.h"

using namespace Omega::Graphics;
using namespace Omega::Math;

namespace
{
	// Many callers copy the bytes of an UTF-8 string, one by one, to a wide string.
	// This joins them again. A text that is already right stays as it is.
	std::wstring DecodeUtf8(std::wstring text)
	{
		std::wstring result;
		for (size_t i = 0; i < text.size();)
		{
			const uint32_t first = static_cast<uint32_t>(text[i]);
			const size_t length = first < 0x80 ? 1 : (first & ~0x1Fu) == 0xC0 ? 2 : (first & ~0x0Fu) == 0xE0 ? 3 : (first & ~0x07u) == 0xF0 ? 4 : 0;
			if (length == 0 || i + length > text.size())
			{
				return text;
			}
			uint32_t character = length == 1 ? first : first & (0x7Fu >> length);
			for (size_t j = 1; j < length; ++j)
			{
				const uint32_t next = static_cast<uint32_t>(text[i + j]);
				if ((next & ~0x3Fu) != 0x80)
				{
					return text;
				}
				character = (character << 6) | (next & 0x3F);
			}
			// The fonts have nothing above 0xFFFF, which wchar_t cannot hold on Windows
			result.push_back(character <= 0xFFFF ? static_cast<wchar_t>(character) : L'?');
			i += length;
		}
		return result;
	}
}

FontRenderer::FontRenderer() noexcept(false)
{
	mFont = std::make_unique<Font>();
}

void FontRenderer::Render()
{
	for (const auto& command : TextCommands)
	{
		mFont->Draw(command.str.c_str(), command.x, command.y, command.size, command.color);
	}
	TextCommands.clear();
	mFont->Render();
}

void FontRenderer::DrawScreenText(std::wstring_view str, const Math::Vector2& position, float fontSize, const Color& color)
{
	DrawScreenText({ std::wstring(str), fontSize, position, color});
}

void FontRenderer::DrawScreenText(TextCommand&& textCommandArgs)
{
	textCommandArgs.str = DecodeUtf8(std::move(textCommandArgs.str));
	TextCommands.push_back(std::move(textCommandArgs));
}
