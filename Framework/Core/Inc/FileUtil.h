#pragma once

#include <cstdio>

namespace Omega::Core
{
	// std::fopen for a std::filesystem::path, including non-ASCII paths on Windows.
	// Returns nullptr when the file cannot be opened.
	std::FILE* FileOpen(const std::filesystem::path& filePath, const char* mode);
}
