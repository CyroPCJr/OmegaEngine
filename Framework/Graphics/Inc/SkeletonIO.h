#pragma once

#include "Skeleton.h"

namespace Omega::Graphics::SkeletonIO
{
	void Write(FILE* file, const Skeleton& skeleton);
	[[nodiscard]] bool Read(FILE* file, Skeleton& skeleton);
}