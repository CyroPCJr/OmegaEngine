#include "Precompiled.h"
#include "FileUtil.h"

std::FILE* Omega::Core::FileOpen(const std::filesystem::path& filePath, const char* mode)
{
#if defined(_WIN32)
	std::FILE* file = nullptr;
	const std::wstring wideMode(mode, mode + std::char_traits<char>::length(mode));
	return _wfopen_s(&file, filePath.c_str(), wideMode.c_str()) == 0 ? file : nullptr;
#else
	return std::fopen(filePath.c_str(), mode);
#endif
}
